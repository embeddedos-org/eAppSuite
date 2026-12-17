// SPDX-License-Identifier: MIT
// eBot client tests: list parsing against a canned loopback HTTP server.
// POSIX only (fork + BSD sockets); tests/CMakeLists.txt builds it on UNIX.
#include "eapps_test.h"
#include "ebot.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

/* Listen on 127.0.0.1 (any free port) and fork a child that answers one
 * request with `body`, then exits. Returns the child's pid, or -1. */
static pid_t serve_once(const char *body, uint16_t *port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return -1;
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t len = sizeof(addr);
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0 || listen(fd, 1) < 0 ||
        getsockname(fd, (struct sockaddr *)&addr, &len) < 0) {
        close(fd);
        return -1;
    }
    *port = ntohs(addr.sin_port);

    pid_t pid = fork();
    if (pid != 0) {
        close(fd);
        return pid;
    }

    int c = accept(fd, NULL, NULL);
    if (c >= 0) {
        char req[4096];
        size_t got = 0;
        while (got < sizeof(req) - 1) {
            ssize_t n = recv(c, req + got, sizeof(req) - 1 - got, 0);
            if (n <= 0)
                break;
            got += (size_t)n;
            req[got] = '\0';
            if (strstr(req, "\r\n\r\n"))
                break;
        }
        char head[128];
        int hl = snprintf(head, sizeof(head),
                          "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n"
                          "Content-Length: %zu\r\nConnection: close\r\n\r\n", strlen(body));
        send(c, head, (size_t)hl, 0);
        send(c, body, strlen(body), 0);
        close(c);
    }
    close(fd);
    _exit(0);
}

/* Like serve_once, but reads the whole request: the headers, then exactly
 * Content-Length body bytes. The child exits 0 only if the body arrived
 * intact: the declared length, every byte the client meant to send (none of
 * them NUL), ending in the closing brace of the JSON object. */
static pid_t serve_checking_body(uint16_t *port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return -1;
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t len = sizeof(addr);
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0 || listen(fd, 1) < 0 ||
        getsockname(fd, (struct sockaddr *)&addr, &len) < 0) {
        close(fd);
        return -1;
    }
    *port = ntohs(addr.sin_port);

    pid_t pid = fork();
    if (pid != 0) {
        close(fd);
        return pid;
    }

    int ok = 0;
    int c = accept(fd, NULL, NULL);
    if (c >= 0) {
        static char req[32768];
        size_t got = 0;
        char *end = NULL;
        while (!end && got < sizeof(req) - 1) {
            ssize_t n = recv(c, req + got, sizeof(req) - 1 - got, 0);
            if (n <= 0)
                break;
            got += (size_t)n;
            req[got] = '\0';
            end = strstr(req, "\r\n\r\n");
        }
        const char *cl = strstr(req, "Content-Length: ");
        if (end && cl && cl < end) {
            size_t want = strtoul(cl + 16, NULL, 10);
            size_t head = (size_t)(end + 4 - req);
            while (got < head + want && got < sizeof(req) - 1) {
                ssize_t n = recv(c, req + got, sizeof(req) - 1 - got, 0);
                if (n <= 0)
                    break;
                got += (size_t)n;
            }
            ok = want > 0 && got == head + want && !memchr(req + head, '\0', want) &&
                 req[head + want - 1] == '}';
        }
        const char *reply = "{\"response\":\"ok\"}";
        char hdr[128];
        int hl = snprintf(hdr, sizeof(hdr),
                          "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n"
                          "Content-Length: %zu\r\nConnection: close\r\n\r\n", strlen(reply));
        send(c, hdr, (size_t)hl, 0);
        send(c, reply, strlen(reply), 0);
        close(c);
    }
    close(fd);
    _exit(ok ? 0 : 1);
}

static void reap(pid_t pid) {
    if (pid > 0)
        waitpid(pid, NULL, 0);
}

static void test_models_listed_once(void) {
    TEST_SUITE("ebot_fetch_models lists each model once");
    const char *body =
        "{\"models\":[{\"name\":\"eai-tiny\",\"tier\":\"micro\",\"params\":\"1B\"},"
        "{\"name\":\"eai-base\",\"tier\":\"standard\",\"params\":\"7B\"}]}";
    uint16_t port = 0;
    pid_t pid = serve_once(body, &port);
    ASSERT_TRUE(pid > 0, "loopback server started");
    if (pid <= 0)
        return;

    ebot_state_t s;
    ebot_state_init(&s, "127.0.0.1", port);
    int rc = ebot_fetch_models(&s);
    reap(pid);

    ASSERT_EQ(rc, 0, "fetch_models returns 0");
    ASSERT_EQ(s.model_count, 2, "two models in the reply, two listed");
    if (s.model_count >= 2) {
        ASSERT_STR_EQ(s.models[0].name, "eai-tiny", "first model");
        ASSERT_STR_EQ(s.models[1].name, "eai-base", "second model");
        ASSERT_STR_EQ(s.models[1].tier, "standard", "second model's tier");
        ASSERT_STR_EQ(s.models[1].params, "7B", "second model's params");
    }
}

static void test_tools_listed_once(void) {
    TEST_SUITE("ebot_fetch_tools lists each tool once");
    const char *body =
        "{\"tools\":[{\"name\":\"calc\",\"description\":\"Evaluate math\",\"permission\":\"none\"},"
        "{\"name\":\"files\",\"description\":\"Read files\",\"permission\":\"read\"}]}";
    uint16_t port = 0;
    pid_t pid = serve_once(body, &port);
    ASSERT_TRUE(pid > 0, "loopback server started");
    if (pid <= 0)
        return;

    ebot_state_t s;
    ebot_state_init(&s, "127.0.0.1", port);
    int rc = ebot_fetch_tools(&s);
    reap(pid);

    ASSERT_EQ(rc, 0, "fetch_tools returns 0");
    ASSERT_EQ(s.tool_count, 2, "two tools in the reply, two listed");
    if (s.tool_count >= 2) {
        ASSERT_STR_EQ(s.tools[0].name, "calc", "first tool");
        ASSERT_STR_EQ(s.tools[1].name, "files", "second tool");
        ASSERT_STR_EQ(s.tools[1].permission, "read", "second tool's permission");
    }
}

/* A message close to the request buffer's size used to push the formatted
 * request past it; send() then read beyond the buffer, and the server got a
 * NUL where the body should have continued. */
static void test_long_message_sent_intact(void) {
    TEST_SUITE("ebot_send_message sends a long message intact");
    static char msg[8100 + 1];
    memset(msg, 'a', sizeof(msg) - 1);
    msg[sizeof(msg) - 1] = '\0';
    uint16_t port = 0;
    pid_t pid = serve_checking_body(&port);
    ASSERT_TRUE(pid > 0, "loopback server started");
    if (pid <= 0)
        return;

    static ebot_state_t s;
    ebot_state_init(&s, "127.0.0.1", port);
    int rc = ebot_send_message(&s, msg);
    int status = 0;
    waitpid(pid, &status, 0);

    ASSERT_EQ(rc, 0, "send_message returns 0");
    ASSERT_TRUE(WIFEXITED(status) && WEXITSTATUS(status) == 0,
                "server received the whole body, as declared, with no stray bytes");
}

int main(void) {
    test_models_listed_once();
    test_tools_listed_once();
    test_long_message_sent_intact();
    TEST_EXIT();
}

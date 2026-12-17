"""
Marketplace page (index.html): every app in the catalogue gets a card.

The inline script in index.html is run in Node with a minimal DOM stub and a
fetch() that serves a catalogue, as tests/test_snake_web.py runs a web app.
The checks count the app cards the page renders under each filter, using the
checked-in data/apps.json and a small catalogue with a category the page has
no entry for. Skipped when Node.js is not installed.
"""

import json
import shutil
import subprocess
from collections import Counter
from pathlib import Path

import pytest

ROOT = Path(__file__).parent.parent
HTML = ROOT / "index.html"
CATALOGUE = ROOT / "data" / "apps.json"
NODE = shutil.which("node")

HARNESS = r"""
const vm = require('vm');
const fs = require('fs');
const [htmlPath, catalogueJson, filtersJson] = process.argv.slice(1);  // node -e
const html = fs.readFileSync(htmlPath, 'utf8');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const catalogue = JSON.parse(catalogueJson);

const els = {};
const el = id => (els[id] = els[id] || {
  id, innerHTML: '', addEventListener() {}, querySelectorAll: () => [],
});
const ctx = vm.createContext({
  document: { getElementById: el },
  fetch: async () => ({ json: async () => catalogue }),
  window: {}, console,
});
vm.runInContext(script, ctx);
setImmediate(() => {
  const out = {};
  for (const cat of JSON.parse(filtersJson)) {
    vm.runInContext(`activeCategory=${JSON.stringify(cat)};renderAll()`, ctx);
    const page = el('app-sections').innerHTML;
    out[cat] = {
      cards: page.split('class="app-card"').length - 1,
      emptyBadges: page.split('category-test-badge">✓ </span>').length - 1,
    };
  }
  out.pills = el('filters').innerHTML;
  process.stdout.write(JSON.stringify(out));
});
"""


def render(catalogue, filters):
    proc = subprocess.run(
        [NODE, "-e", HARNESS, str(HTML), json.dumps(catalogue), json.dumps(filters)],
        check=False,
        capture_output=True,
        text=True,
        timeout=60,
    )
    assert proc.returncode == 0, proc.stderr
    return json.loads(proc.stdout)


pytestmark = pytest.mark.skipif(NODE is None, reason="Node.js not installed")


def test_all_apps_shows_every_app_in_the_catalogue():
    catalogue = json.loads(CATALOGUE.read_text(encoding="utf-8"))
    result = render(catalogue, ["all"])
    assert result["all"]["cards"] == len(catalogue["apps"])
    assert result["all"]["emptyBadges"] == 0


@pytest.mark.parametrize("category", ["extensions", "mobile"])
def test_category_filter_shows_its_apps_and_has_a_pill(category):
    catalogue = json.loads(CATALOGUE.read_text(encoding="utf-8"))
    count = Counter(app["category"] for app in catalogue["apps"])[category]
    assert count > 0, f"no {category} apps in data/apps.json"
    result = render(catalogue, [category])
    assert result[category]["cards"] == count
    assert f'data-cat="{category}"' in result["pills"]
    assert f"({count})" in result["pills"]


def test_a_category_the_page_does_not_know_is_still_shown():
    app = {"name": "Probe", "description": "d", "platform": ["web"]}
    catalogue = {
        "apps": [
            dict(app, id="a", category="native"),
            dict(app, id="b", category="not-a-known-category"),
        ]
    }
    assert render(catalogue, ["all"])["all"]["cards"] == 2

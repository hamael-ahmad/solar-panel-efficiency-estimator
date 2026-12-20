"""Optional browser checks: pip install playwright; playwright install chromium.
   Run from any directory. Set CHROMIUM_PATH to an existing Chromium executable.
"""
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from threading import Thread
import os

from playwright.sync_api import sync_playwright, expect

ROOT = Path(__file__).resolve().parents[2]
PAGES = ("index.html", "estimator.html", "monthly-analysis.html",
         "optimization.html", "weather-locations.html", "reports.html", "about.html")


class QuietHandler(SimpleHTTPRequestHandler):
    def log_message(self, *_):
        pass


def check(browser, base):
    # Desktop and direct-page access at a subpath (GitHub Pages-style).
    context = browser.new_context(viewport={"width": 1440, "height": 1000},
                                  color_scheme="light", accept_downloads=True)
    page = context.new_page()
    page.route("https://api.open-meteo.com/**", lambda route: route.abort())
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    for path in PAGES:
        assert page.goto(base + path).status == 200
        expect(page.locator("main")).to_have_attribute("data-page", path)
        expect(page.locator("#primary-nav a[aria-current=page]")).to_have_attribute("href", path)
    page.goto(base)
    page.keyboard.press("Tab")
    expect(page.get_by_text("Skip to content", exact=True)).to_be_focused()
    page.keyboard.press("Enter")
    expect(page.locator("main")).to_be_focused()
    page.get_by_role("button", name="Switch to dark theme").click()
    page.locator("#font-scale").select_option("1.25")
    page.evaluate("window.navigationSentinel = 42")
    for path in PAGES[1:]:
        page.locator(f'#primary-nav a[href="{path}"]').click()
        expect(page.locator("main")).to_have_attribute("data-page", path)
        expect(page.locator("html")).to_have_attribute("data-theme", "dark")
        expect(page.locator("#font-scale")).to_have_value("1.25")
        assert page.evaluate("window.navigationSentinel") == 42
        expect(page.locator("main")).to_be_focused()
    page.go_back()
    expect(page.locator("main")).to_have_attribute("data-page", "reports.html")
    page.go_forward()
    expect(page.locator("main")).to_have_attribute("data-page", "about.html")
    page.route("**/optimization.html", lambda route: route.abort())
    page.locator('#primary-nav a[href="optimization.html"]').click()
    expect(page.locator("#navigation-feedback")).to_contain_text("Could not load")
    expect(page.locator("main")).to_have_attribute("data-page", "about.html")
    expect(page.locator("html")).to_have_attribute("data-theme", "dark")
    page.unroute("**/optimization.html")
    page.locator('#primary-nav a[href="optimization.html"]').click()
    expect(page.locator("main")).to_have_attribute("data-page", "optimization.html")
    for path in ("weather-locations.html", "reports.html"):
        page.locator(f'#primary-nav a[href="{path}"]').click()
        expect(page.locator("main")).to_have_attribute("data-page", path)
        with page.expect_download() as event:
            page.locator('main a[download]').click()
        assert event.value.path().read_bytes() == (ROOT / "data/weather_monthly.csv").read_bytes()
    assert page.evaluate("localStorage.length + sessionStorage.length") == 0
    page.reload()
    expect(page.locator("html")).to_have_attribute("data-theme", "light")
    expect(page.locator("#font-scale")).to_have_value("1")
    assert not errors, errors
    context.close()

    # Every page at common viewport sizes and both appearance settings.
    for width in (320, 390, 768, 1024, 1280, 1440):
        context = browser.new_context(viewport={"width": width, "height": 844},
                                      color_scheme="light", reduced_motion="reduce")
        page = context.new_page()
        page.route("https://api.open-meteo.com/**", lambda route: route.abort())
        for path in PAGES:
            page.goto(base + path)
            for theme in ("light", "dark"):
                if theme == "dark":
                    page.get_by_role("button", name="Switch to dark theme").click()
                for scale in ("1", "1.25"):
                    page.locator("#font-scale").select_option(scale)
                    actual=page.evaluate("parseFloat(getComputedStyle(document.documentElement).fontSize)")
                    assert abs(actual - 16 * float(scale)) < .1, (width,path,theme,scale,actual)
                    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth"), (width, path, theme, scale)
            if width <= 1280:
                menu = page.locator("#menu-toggle")
                menu.click()
                expect(menu).to_have_attribute("aria-expanded", "true")
                expect(page.locator("#primary-nav")).to_be_visible()
                assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
                page.keyboard.press("Escape")
                expect(menu).to_have_attribute("aria-expanded", "false")
                expect(menu).to_be_focused()
        context.close()

    # Graceful non-JS navigation.
    context = browser.new_context(java_script_enabled=False)
    page = context.new_page()
    page.route("https://api.open-meteo.com/**", lambda route: route.abort())
    page.goto(base)
    page.get_by_role("navigation", name="Main navigation").get_by_text("Estimator", exact=True).click()
    expect(page.locator("main")).to_have_attribute("data-page", "estimator.html")
    context.close()


if __name__ == "__main__":
    server = ThreadingHTTPServer(("127.0.0.1", 0),
                                partial(QuietHandler, directory=str(ROOT)))
    Thread(target=server.serve_forever, daemon=True).start()
    try:
        with sync_playwright() as p:
            options = {"headless": True}
            if os.environ.get("CHROMIUM_PATH"):
                options["executable_path"] = os.environ["CHROMIUM_PATH"]
            browser = p.chromium.launch(**options)
            try:
                check(browser, f"http://127.0.0.1:{server.server_port}/web/")
            finally:
                browser.close()
        print("Foundation browser tests passed.")
    finally:
        server.shutdown()

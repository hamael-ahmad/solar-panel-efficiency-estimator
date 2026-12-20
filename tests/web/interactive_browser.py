"""Milestone 6 browser test, requires installed Playwright Chromium.
   python3 tests/web/interactive_browser.py
   Optional CHROMIUM_PATH points to a working Chromium executable.
"""
from functools import partial
from http.server import ThreadingHTTPServer
from threading import Thread
import os

from playwright.sync_api import expect, sync_playwright
from foundation_browser import ROOT, QuietHandler


def metric(page, label):
    return page.locator(".metric").filter(has=page.get_by_text(label, exact=True)).locator(".metric-value")


def visit(page, path):
    # Click actual navigation, rather than reloading and clearing in-memory state.
    page.locator(f'#primary-nav a[href="{path}"]').click()
    expect(page.locator("main")).to_have_attribute("data-page", path)


def check(browser, base):
    context = browser.new_context(viewport={"width":1440,"height":1000}, color_scheme="light")
    page = context.new_page()
    page.route("https://api.open-meteo.com/**",lambda route:route.abort())
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    page.goto(base)
    page.get_by_role("link",name="Start estimating").click()
    expect(page.locator("#estimator-results")).to_be_visible()
    expect(metric(page,"Annual energy")).to_contain_text("7,926.30")
    expect(page.locator("#capacity")).to_contain_text("5.50 kW")
    page.locator("#count").fill("20")
    expect(metric(page,"Annual energy")).to_contain_text("15,852.59")
    page.locator("#count").fill("")
    expect(page.locator("#estimator-results")).to_be_hidden()
    expect(page.locator("#page-status")).to_contain_text("Panel quantity")
    page.locator("#count").fill("10")
    expect(metric(page,"Annual energy")).to_contain_text("7,926.30")
    page.locator("#watt-preset").select_option("450")
    expect(page.locator("#watts")).to_have_value("450")
    page.locator("#watts").fill("550")
    expect(page.locator("#watt-preset")).to_have_value("550")
    page.get_by_role("button",name="East",exact=True).click()
    expect(page.locator("#direction")).to_have_value("East")
    expect(metric(page,"Annual energy")).to_contain_text("6,341.04")
    page.get_by_role("button",name="Use optimal direction").click()
    expect(page.locator("#direction")).to_have_value("South")
    page.locator("#tilt-slider").fill("0")
    expect(page.locator("#tilt")).to_have_value("0")
    expect(metric(page,"Annual energy")).to_contain_text("6,595.61")
    page.get_by_role("button",name="Reset configuration").click()
    expect(page.locator("#tilt")).to_have_value("34")
    page.locator("#pr").fill("0")
    expect(metric(page,"Annual energy")).to_contain_text("0.00")
    page.locator("#pr").fill("0.85")
    page.locator("#tariff").fill("0")
    expect(metric(page,"Indicative annual value")).to_contain_text("PKR 0")
    page.locator("#tariff").fill("50")
    visit(page,"monthly-analysis.html")
    expect(metric(page,"Annual production")).to_contain_text("7,926.30")
    expect(page.locator("#monthly-results tbody tr")).to_have_count(12)
    page.locator("#monthly-results .chart-access summary").click()
    first_bar = page.locator("#monthly-results .chart-bar").first
    first_bar.click()
    expect(first_bar).to_have_attribute("aria-pressed","true")
    expect(page.locator(".chart-detail")).to_contain_text("Jan:")
    page.locator("#monthly-city").select_option("Karachi")
    expect(page.locator("#monthly-config")).to_contain_text("Karachi")
    visit(page,"estimator.html")
    expect(page.locator("#city")).to_have_value("Karachi")
    visit(page,"optimization.html")
    expect(page.locator("#optimum-content .chart-bar")).to_have_count(8)
    page.get_by_role("button",name="Apply optimum").click()
    expect(page.locator("#optimization-config")).to_contain_text("24.8607")
    expect(page.locator("#comparison-inputs .comparison-row")).to_have_count(3)
    page.get_by_role("button",name="Add configuration").click()
    expect(page.locator("#comparison-inputs .comparison-row")).to_have_count(4)
    page.locator("#case-tilt-3").fill("91")
    expect(page.locator("#comparison-error")).to_be_visible()
    expect(page.locator("#comparison-content .chart-bar")).to_have_count(0)
    page.locator("#case-tilt-3").fill("30")
    expect(page.locator("#comparison-content .chart-bar")).to_have_count(4)
    page.get_by_role("button",name="Remove configuration 4").click()
    expect(page.locator("#comparison-inputs .comparison-row")).to_have_count(3)
    visit(page,"weather-locations.html")
    expect(page.locator("#weather-city")).to_have_value("Karachi")
    expect(page.locator("#weather-results tbody tr")).to_have_count(12)
    page.locator("#weather-city").select_option("Quetta")
    page.get_by_role("button",name="Reload historical data").click()
    expect(page.locator("#weather-results")).to_be_visible()
    expect(page.locator("#weather-location")).to_contain_text("latitude")
    page.route("**/data/weather_monthly.csv",lambda route:route.abort())
    page.get_by_role("button",name="Reload historical data").click()
    expect(page.locator("#weather-results")).to_be_hidden()
    expect(page.locator("#page-status")).to_contain_text("Could not load")
    page.unroute("**/data/weather_monthly.csv")
    page.get_by_role("button",name="Retry historical data").click()
    expect(page.locator("#weather-results")).to_be_visible()
    visit(page,"reports.html")
    page.locator("#report-name").fill("<b>Demo</b>")
    expect(page.locator("#report-preview")).to_contain_text("Prepared for: <b>Demo</b>")
    assert page.locator("#report-preview b").count()==0
    visit(page,"estimator.html")
    expect(page.locator("#city")).to_have_value("Quetta")
    visit(page,"reports.html")
    expect(page.locator("#report-name")).to_have_value("<b>Demo</b>")
    assert page.evaluate("localStorage.length + sessionStorage.length")==0
    page.reload()
    expect(page.locator("#report-name")).to_have_value("")
    assert not errors, errors
    context.close()


if __name__=="__main__":
    server=ThreadingHTTPServer(("127.0.0.1",0),partial(QuietHandler,directory=str(ROOT)))
    Thread(target=server.serve_forever,daemon=True).start()
    try:
        with sync_playwright() as p:
            kwargs={"headless":True}
            if os.environ.get("CHROMIUM_PATH"):
                kwargs["executable_path"]=os.environ["CHROMIUM_PATH"]
            browser=p.chromium.launch(**kwargs)
            try:
                check(browser,f"http://127.0.0.1:{server.server_port}/web/")
            finally:
                browser.close()
        print("Interactive browser workflow passed.")
    finally:
        server.shutdown()

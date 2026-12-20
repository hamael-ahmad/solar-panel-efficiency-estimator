"""Real Chromium integration of actual bundled ERA5 assets and Chart.js.
External fetch error/success responses are controlled in this deterministic test.
Raw bundled data are actual downloaded, checksum-verified Open-Meteo responses.
"""
from datetime import datetime, timezone, timedelta
from functools import partial
from http.server import ThreadingHTTPServer
from pathlib import Path
from threading import Thread
import os, re, json
from playwright.sync_api import expect, sync_playwright
from foundation_browser import ROOT, QuietHandler
from interactive_browser import metric, visit

def check(browser, base):
    context=browser.new_context(viewport={"width":1440,"height":1000},color_scheme="light")
    page=context.new_page()
    errors=[]; requests=[]
    page.on("pageerror",lambda error:errors.append(str(error)))
    page.on("request",lambda r:requests.append(r.url))
    # External archive refresh mocked to fail; real static fallback must pass.
    page.route("https://archive-api.open-meteo.com/**",lambda route:route.abort())
    current_route="https://api.open-meteo.com/**"
    def current(route):
        stamp=datetime.now(timezone(timedelta(hours=5))).strftime("%Y-%m-%dT%H:%M")
        body={"timezone":"Asia/Karachi","utc_offset_seconds":18000,"current_units":{"time":"iso8601","temperature_2m":"°C","relative_humidity_2m":"%","cloud_cover":"%","wind_speed_10m":"km/h"},
            "current":{"time":stamp,"temperature_2m":18.5,"relative_humidity_2m":45,"cloud_cover":12,"wind_speed_10m":8}}
        route.fulfill(status=200,headers={"Access-Control-Allow-Origin":"*","Content-Type":"application/json"},body=json.dumps(body))
    page.route(current_route,current)
    page.goto(base+"estimator.html")
    expect(metric(page,"Annual energy")).to_contain_text("7,926.30")
    page.locator("#model").select_option("advanced")
    expect(page.locator("#data-source")).to_have_value("hourly")
    expect(metric(page,"Annual energy")).to_contain_text("9,705.92",timeout=15000)
    expect(page.locator("#page-status")).to_contain_text("bundled verified archive")
    expect(page.get_by_text("8,507.56 kWh",exact=True)).to_be_visible()
    expect(page.get_by_text("14.09%",exact=True)).to_be_visible()
    assert page.evaluate("Chart.version")=="4.4.9"
    assert page.evaluate("Array.from(document.querySelectorAll('canvas[data-chart]')).every(c=>!!Chart.getChart(c))")
    page.locator("#theme-toggle").click()
    assert page.evaluate("Chart.getChart(document.querySelector('canvas')).getDatasetMeta(0).data[0].options.backgroundColor === getComputedStyle(document.documentElement).getPropertyValue('--primary').trim()")
    page.locator("#theme-toggle").click()
    before=sum("hourly/" in url or "archive-api.open-meteo.com" in url for url in requests)
    page.locator("#count").fill("20")
    expect(metric(page,"Annual energy")).to_contain_text("19,411.84")
    page.locator("#count").fill("10")
    assert sum("hourly/" in url or "archive-api.open-meteo.com" in url for url in requests)==before
    page.locator("#model").select_option("standard")
    expect(metric(page,"Annual energy")).to_contain_text("8,507.56")
    page.locator("#model").select_option("advanced")
    expect(metric(page,"Annual energy")).to_contain_text("9,705.92")
    page.locator("#refresh-archive").click()
    expect(page.locator("#page-status")).to_contain_text("Live archive failed",timeout=20000)
    expect(metric(page,"Annual energy")).to_contain_text("9,705.92")
    # Successful archive refresh using the exact previously downloaded API response.
    page.unroute("https://archive-api.open-meteo.com/**")
    raw=(ROOT/"web/data/hourly/islamabad.json").read_bytes()
    page.route("https://archive-api.open-meteo.com/**",lambda route:route.fulfill(status=200,headers={"Access-Control-Allow-Origin":"*","Content-Type":"application/json"},body=raw))
    page.locator("#refresh-archive").click()
    expect(page.locator("#page-status")).to_contain_text("live archive retrieval")
    expect(metric(page,"Annual energy")).to_contain_text("9,705.92")
    page.unroute("https://archive-api.open-meteo.com/**")
    page.route("https://archive-api.open-meteo.com/**",lambda route:route.abort())
    visit(page,"optimization.html")
    expect(page.locator("#optimum-content")).to_contain_text("33.00")
    expect(page.locator("#optimum-content .chart-bar")).to_have_count(8)
    page.get_by_role("button",name="Apply optimum").click()
    expect(page.locator("#optimization-config")).to_contain_text("33° South")
    visit(page,"monthly-analysis.html")
    expect(page.locator("#monthly-config")).to_contain_text("Advanced")
    expect(page.locator("#monthly-results tbody tr")).to_have_count(12)
    visit(page,"weather-locations.html")
    expect(page.locator("#current-weather")).to_contain_text("18.5",timeout=10000)
    expect(page.locator("#weather-results")).to_contain_text("8760 validated intervals")
    page.unroute(current_route);page.route(current_route,lambda route:route.abort())
    page.locator("#refresh-current").click()
    expect(page.locator("#current-weather")).to_contain_text("Current weather unavailable")
    expect(page.locator("#current-weather")).not_to_contain_text("18.5")
    # Both hourly sources fail for a previously unrequested city.
    page.route("**/hourly/quetta.json",lambda route:route.abort())
    visit(page,"estimator.html")
    page.locator("#city").select_option("Quetta")
    expect(page.locator("#page-status")).to_contain_text("Advanced unavailable",timeout=20000)
    expect(page.locator("#estimator-results")).to_be_hidden()
    page.locator("#model").select_option("standard")
    expect(page.locator("#page-status")).to_contain_text("original monthly Standard fallback")
    expect(page.locator("#estimator-results")).to_be_visible()
    expect(page.locator("#estimator-results")).not_to_contain_text("Advanced annual estimate")
    page.locator("#data-source").select_option("monthly")
    expect(page.locator("#model")).to_have_value("standard")
    assert page.evaluate("localStorage.length+sessionStorage.length")==0
    assert not errors,errors
    context.close()

if __name__=="__main__":
    server=ThreadingHTTPServer(("127.0.0.1",0),partial(QuietHandler,directory=str(ROOT)))
    Thread(target=server.serve_forever,daemon=True).start()
    try:
        with sync_playwright() as p:
            options={"headless":True}
            if os.environ.get("CHROMIUM_PATH"):options["executable_path"]=os.environ["CHROMIUM_PATH"]
            browser=p.chromium.launch(**options)
            try:check(browser,f"http://127.0.0.1:{server.server_port}/web/")
            finally:browser.close()
        print("Advanced browser workflow passed; actual bundled data, paired model charts, source switching, cache, fallback and current weather response handling verified.")
    finally:server.shutdown()

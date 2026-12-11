"""Render and check the standalone design study; requires Playwright and Chromium."""
from pathlib import Path
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import threading
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
DESIGN = ROOT / 'docs/design'
server = ThreadingHTTPServer(('127.0.0.1', 0), partial(SimpleHTTPRequestHandler, directory=str(ROOT)))
threading.Thread(target=server.serve_forever, daemon=True).start()
with sync_playwright() as playwright:
    browser = playwright.chromium.launch(executable_path='/usr/bin/chromium', headless=True)
    page = browser.new_page(viewport={'width': 1500, 'height': 1000}, device_scale_factor=1)
    errors = []
    page.on('pageerror', lambda error: errors.append(str(error)))
    page.goto(f'http://127.0.0.1:{server.server_port}/docs/design/themes.html')
    assert page.locator('.window').count() == 3
    assert page.locator('img').evaluate_all('(images) => images.every(image => image.complete && image.naturalWidth > 0)')
    page.get_by_role('button', name='Linux', exact=True).click()
    assert page.locator('.platform-label').all_text_contents() == ['CADRE LINUX — MAQUETTE'] * 3
    page.get_by_role('switch').first.click()
    assert page.get_by_role('switch').first.get_attribute('aria-checked') == 'false'
    page.get_by_role('switch').first.click()
    page.locator('#state').select_option('error')
    assert page.locator('.state-error').count() == 3
    assert page.get_by_role('button', name='Copier le code', exact=True).first.is_disabled()
    page.locator('#state').select_option('connected')
    assert page.locator('.state-text').all_text_contents() == ['Recopie en cours'] * 3
    page.locator('#state').select_option('ready')
    # Compact comparison captures are separate from the full interactive study.
    page.set_viewport_size({'width': 1500, 'height': 830})
    page.add_style_tag(content='''
        body {padding:32px;background:#f4f3ee}
        header,.hero,.controls,.recommendation,.fine,.annotation,.palette,.study-footer {display:none!important}
        main {max-width:none;padding:0;display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:22px}
        .study {border:0;padding:0;min-width:0}
        .study-heading {margin:0 0 20px;min-height:96px}
        .descriptor {max-width:360px}
        .stage {display:flex;justify-content:center;align-items:flex-start;min-height:610px;padding:32px 18px;gap:0}
        .stage>div {width:100%}
        .window {margin:0 auto}
    ''')
    for platform in ('linux', 'windows'):
        page.evaluate('(platform) => {document.body.classList.toggle("linux", platform === "linux"); document.querySelectorAll(".platform-label").forEach(label => label.textContent = `CADRE ${platform.toUpperCase()} — MAQUETTE`)}', platform)
        page.screenshot(path=str(DESIGN / f'themes-{platform}.png'), full_page=True)
    # The source document must remain usable without horizontal scrolling.
    page.reload()
    for width in (390, 768, 1280):
        page.set_viewport_size({'width': width, 'height': 900})
        assert page.evaluate('document.documentElement.scrollWidth <= innerWidth'), f'Overflow at {width}px'
    assert not errors, errors
    browser.close()
server.shutdown()
server.server_close()
print('Three themes checked: logos, platform frames, sound, connection states and responsive layouts')

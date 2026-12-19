from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image
import sys
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=sys.argv[1],args=['--no-sandbox'])
    page=b.new_page()
    page.goto((Path(__file__).resolve().parents[1]/'ui/instances.html').as_uri())
    page.locator('[type=file]').set_input_files(Path(sys.argv[2]).resolve())
    page.locator('canvas').wait_for(timeout=4000)
    assert '可见 2' in page.inner_text('#status')
    page.locator('canvas').click()
    assert '-2147483601' in page.inner_text('#info')
    with page.expect_download() as d:
        page.click('#save')
    im=Image.open(d.value.path()).convert('RGBA')
    assert im.size==(128,80) and im.getchannel('A').getbbox()==(40,24,88,56)
    assert im.getpixel((64,40))==(255,255,255,255)
    page.click('#reset')
    page.fill('[type=search]','2147483602')
    assert page.locator('#list button').count()==1
    page.click('#list button')
    assert '4608' in page.inner_text('#info')
    b.close()
    print('PASS offline map, pixel click, signed IDs, search, transparent PNG')

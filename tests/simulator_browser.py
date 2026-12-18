from pathlib import Path
from playwright.sync_api import sync_playwright

with sync_playwright() as playwright:
    browser=playwright.chromium.launch(executable_path='/usr/bin/chromium',headless=True)
    page=browser.new_page(viewport={'width':850,'height':650})
    page.set_default_timeout(3000)
    page.set_content(Path('simulator/index.html').read_text())
    click=lambda key:page.click('#'+key)
    def screen(text):
        assert text in page.inner_text('#screen')
    def sent(n):
        assert f'Envios simulados: {n}' in page.inner_text('#log')
    png=Path('private/logo-cezbyte.png')
    if png.exists():
        page.set_input_files('#file',png)
        page.wait_for_function('document.querySelector("img")?.naturalWidth > 0')
        page.wait_for_selector('#hold')
    page.hover('#hold')
    page.mouse.down()
    screen('Ouvindo')
    page.mouse.up()
    screen('Pensando')
    click('right')
    screen('QR simulado')
    for key in ('link','open','text','reviewText','cancel','audio','reviewAudio'):
        click(key)
    sent(0)
    click('send')
    sent(1)
    click('radio')
    click('radio')
    sent(1)
    assert 'desconhecido' in page.inner_text('#log')
    for key in ('right','open','text','reviewText','send','accepted'):
        click(key)
    screen('Entrega não confirmada')
    click('delivered')
    screen('Entregue')
    sent(2)
    click('left')
    click('about')
    screen('host-0.1')
    click('prefs')
    click('restart')
    page.wait_for_selector('#hold')
    screen('Segure para falar')
    browser.close()
    print('Navegação, voz, revisão, envio, desconexão e ajustes simulados OK')

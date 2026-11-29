// Real file:// reader checks through Chromium's headless DevTools pipe.
// No desktop automation, content server or browser automation dependencies.
import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { mkdir, readFile, writeFile } from 'node:fs/promises';
import { fileURLToPath, pathToFileURL } from 'node:url';

const root = new URL('./', import.meta.url);
const output = new URL('internal/browser-check/', root);
await mkdir(output, { recursive: true });
const browserPath = process.env.CYDOC_BROWSER || 'C:/Program Files/Google/Chrome/Application/chrome.exe';
const browser = spawn(browserPath, [
    '--headless=new', '--remote-debugging-pipe', '--no-first-run', '--no-default-browser-check',
    '--disable-background-networking', '--disable-component-update', '--disable-sync',
    '--disable-extensions', '--disable-features=Translate,MediaRouter',
    '--user-data-dir=' + fileURLToPath(new URL('profile-' + Date.now(), output)),
], { stdio: ['ignore', 'ignore', 'pipe', 'pipe', 'pipe'], windowsHide: true });
let serial = 0, buffer = '', stderr = '';
const pending = new Map(), exceptions = [], failures = [], remote = [], checks = [];
browser.stderr.on('data', data => { stderr += data; });
browser.on('error', error => { for (const item of pending.values()) item.reject(error); });
browser.stdio[4].on('data', data => {
    buffer += data;
    let end;
    while ((end = buffer.indexOf('\0')) >= 0) {
        const part = buffer.slice(0, end); buffer = buffer.slice(end + 1);
        if (!part) continue;
        const message = JSON.parse(part);
        if (message.id) {
            const item = pending.get(message.id);
            if (!item) continue;
            pending.delete(message.id); clearTimeout(item.timer);
            message.error ? item.reject(new Error(JSON.stringify(message.error))) : item.resolve(message.result);
        } else if (message.method === 'Runtime.exceptionThrown') exceptions.push(message.params.exceptionDetails);
        else if (message.method === 'Network.loadingFailed') failures.push(message.params);
        else if (message.method === 'Network.requestWillBeSent' && /^https?:/.test(message.params.request.url)) remote.push(message.params.request.url);
    }
});
function cdp(method, params = {}, sessionId) {
    return new Promise((resolve, reject) => {
        const id = ++serial;
        const timer = setTimeout(() => { pending.delete(id); reject(new Error('DevTools timeout: ' + method + '\n' + stderr.slice(-1000))); }, 15000);
        pending.set(id, { resolve, reject, timer });
        browser.stdio[3].write(JSON.stringify({ id, method, params, ...(sessionId ? { sessionId } : {}) }) + '\0');
    });
}
let session;
const call = (method, params) => cdp(method, params, session);
async function evaluate(expression) {
    const result = await call('Runtime.evaluate', { expression, returnByValue: true, awaitPromise: true });
    if (result.exceptionDetails) throw new Error(JSON.stringify(result.exceptionDetails));
    return result.result.value;
}
async function until(expression) {
    const started = Date.now();
    while (Date.now() - started < 10000) {
        if (await evaluate(expression)) return;
        await new Promise(resolve => setTimeout(resolve, 75));
    }
    throw new Error('Reader condition timed out: ' + expression);
}
async function route(locale, page, anchor = '') {
    const hash = '#/' + locale + '/' + page + (anchor ? '/' + anchor : '');
    await evaluate('location.hash=' + JSON.stringify(hash));
    await until(`document.querySelector('article')?.lang === ${JSON.stringify(locale)} && document.querySelector('article #${anchor || (page === 'welcome' ? 'start' : page === 'mcp' ? 'connect' : page === 'assistant' ? 'chat' : page === 'inventory' ? 'connectors' : page === 'desktop' ? 'background' : 'inventory')}')`);
}
async function screenshot(name) {
    const shot = await call('Page.captureScreenshot', { format: 'png' });
    await writeFile(new URL(name + '.png', output), Buffer.from(shot.data, 'base64'));
}
async function pressEscape() {
    for (const type of ['rawKeyDown', 'keyUp']) await call('Input.dispatchKeyEvent', { type, key: 'Escape', code: 'Escape', windowsVirtualKeyCode: 27, nativeVirtualKeyCode: 27 });
}
try {
    const version = await cdp('Browser.getVersion');
    const target = await cdp('Target.createTarget', { url: 'about:blank' });
    session = (await cdp('Target.attachToTarget', { targetId: target.targetId, flatten: true })).sessionId;
    for (const domain of ['Page', 'Runtime', 'Network']) await call(domain + '.enable');
    await call('Network.emulateNetworkConditions', { offline: true, latency: 0, downloadThroughput: 0, uploadThroughput: 0 });
    await call('Emulation.setDeviceMetricsOverride', { width: 1440, height: 1000, deviceScaleFactor: 1, mobile: false });
    const reader = pathToFileURL(fileURLToPath(new URL('../Documentation/Documentation.html', root))).href;
    await call('Page.navigate', { url: reader + '#/en/welcome' });
    await until("document.querySelector('article #start') && document.querySelector('[data-cydoc-module=image]')");
    await evaluate('document.querySelector("[data-cydoc-module=image]").scrollIntoView()');
    await until('document.querySelector(".cy-image .media-stage")');
    assert.equal(await evaluate('document.title'), 'Get started — CyMCPHub');
    assert.equal(await evaluate('document.querySelectorAll(".locale-control option").length'), 2);
    assert.ok(await evaluate('document.querySelector(".pagination-next").hash.includes("inventory/connectors")'));
    assert.equal(await evaluate('document.querySelector(".pagination-previous")'), null);
    await until('[...document.images].every(image => image.complete && image.naturalWidth > 0)');
    checks.push('Offline entry, logo/images, language choices and first learning-path destination');
    await evaluate('document.querySelector(".cy-image [data-action=expand]").click()');
    assert.ok(await evaluate('document.querySelector(".cy-image").classList.contains("media-expanded")'));
    await pressEscape();
    assert.equal(await evaluate('document.querySelector(".cy-image").classList.contains("media-expanded")'), false);
    await evaluate('document.querySelector(".diagram-expand").click()');
    assert.ok(await evaluate('document.querySelector(".diagram-dialog").open'));
    assert.ok(await evaluate('document.querySelector(".diagram-dialog .diagram-description").textContent.includes("Hub")'));
    await pressEscape();
    await until('!document.querySelector(".diagram-dialog").open');
    assert.ok(await evaluate('document.activeElement.classList.contains("diagram-expand")'));
    checks.push('Image and diagram enlargement, text alternative, Escape and restored focus');
    await evaluate('window.scrollTo(0,0)');
    await screenshot('welcome-en-desktop');

    // Use the actual language selector, then exercise every preserved public anchor.
    await evaluate('const language=document.querySelector(".locale-control select"); language.value="fr"; language.dispatchEvent(new Event("change",{bubbles:true}));');
    await until('document.querySelector("article")?.lang === "fr"');
    const compatibility = JSON.parse(await readFile(new URL('compatibility.json', root), 'utf8'));
    for (const locale of ['en', 'fr']) for (const [page, anchors] of Object.entries(compatibility)) {
        for (const anchor of anchors) await route(locale, page, anchor);
    }
    checks.push('Language switch and every pre-migration page/anchor in EN and FR');

    await route('fr', 'welcome', 'start');
    await evaluate('document.querySelector(".pagination-next").click()');
    await until('location.hash === "#/fr/inventory/connectors" && document.querySelector("article #connectors")');
    await evaluate('[...document.querySelectorAll(".side-nav a")].find(link=>link.hash==="#/fr/assistant").click()');
    await until('document.querySelector("article #chat")');
    checks.push('Learning-path and nested tree navigation');

    for (const locale of ['en', 'fr']) {
        await route(locale, 'mcp', 'workflow');
        await until('document.querySelectorAll(".cy-graph .graph-node").length === 4');
        await evaluate('document.querySelector(".graph-text-view").open=true; document.querySelector(".graph-text-view summary").dispatchEvent(new Event("toggle"));');
        await until('document.querySelectorAll(".graph-node-list > li").length === 4');
        assert.ok(await evaluate('document.querySelector(".graph-text-view").textContent.includes("mcp_tools")'));
        await evaluate('document.querySelector("[data-graph=explore]").click()');
        assert.ok(await evaluate('document.querySelector(".cy-graph").classList.contains("is-exploring")'));
        await pressEscape();
        assert.equal(await evaluate('document.querySelector(".cy-graph").classList.contains("is-exploring")'), false);
        await evaluate('document.querySelector(".cy-graph").scrollIntoView({block:"start",behavior:"instant"}); window.scrollBy({top:-125,behavior:"instant"})');
        await evaluate('new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)))');
        await screenshot('workflow-' + locale + '-desktop');
        checks.push(locale + ': graph rendering, text alternative and Escape from exploration');
    }

    await route('en', 'welcome', 'reader');
    await evaluate('const field=document.querySelector("[data-header-search]"); field.focus(); field.value="access profile"; field.dispatchEvent(new Event("input",{bubbles:true}));');
    await until('document.querySelectorAll(".search-result").length > 0');
    assert.ok(await evaluate('[...document.querySelectorAll(".search-result")].some(a=>a.hash.includes("mcp") || a.hash.includes("troubleshooting"))'));
    assert.equal(await evaluate('document.querySelector(".search-dialog").textContent.includes("Documentation integration notes for coding assistants")'), false);
    await pressEscape();
    await evaluate('const searchField=document.querySelector("[data-header-search]"); searchField.value=""; searchField.dispatchEvent(new Event("input",{bubbles:true})); searchField.blur();');
    await pressEscape();
    checks.push('Live local search returns relevant guide/section destinations without AI guidance');

    for (const locale of ['en', 'fr']) {
        await call('Emulation.setDeviceMetricsOverride', { width: 390, height: 844, deviceScaleFactor: 1, mobile: true });
        await route(locale, 'welcome', 'start');
        assert.ok(await evaluate('document.documentElement.scrollWidth <= innerWidth + 1'), 'No narrow-page horizontal overflow');
        await screenshot('welcome-' + locale + '-narrow');
        await route(locale, 'mcp', 'workflow');
        await until('document.querySelector(".cy-graph .graph-node")');
        assert.ok(await evaluate('document.documentElement.scrollWidth <= innerWidth + 1'), 'No narrow-graph page overflow');
        await evaluate('document.querySelector(".cy-graph").scrollIntoView({block:"start",behavior:"instant"}); window.scrollBy({top:-125,behavior:"instant"})');
        await evaluate('new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)))');
        await screenshot('workflow-' + locale + '-narrow');
    }
    checks.push('EN/FR narrow layouts at 390 × 844, including interactive graph');
    assert.deepEqual(exceptions, [], 'Uncaught browser exceptions');
    assert.deepEqual(failures.filter(failure => !failure.canceled), [], 'Failed local resources');
    assert.deepEqual(remote, [], 'No runtime HTTP(S) requests');
    await writeFile(new URL('report.json', output), JSON.stringify({ browser: version.product, url: reader, offline: true, checks, exceptions, failures, remote }, null, 2));
    console.log(`Verified ${checks.length} file:// browser scenarios in ${version.product}, offline. Screenshots: ${fileURLToPath(output)}`);
} catch (error) {
    await screenshot('failure').catch(() => {});
    await writeFile(new URL('failure.json', output), JSON.stringify({ error: String(error), exceptions, failures, remote, body: await evaluate('document.body.innerText').catch(() => ''), stderr }, null, 2));
    throw error;
} finally {
    await cdp('Browser.close').catch(() => browser.kill());
    for (const item of pending.values()) clearTimeout(item.timer);
}

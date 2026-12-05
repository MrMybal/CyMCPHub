import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { access, copyFile, readFile } from 'node:fs/promises';

const read = (path) => readFile(new URL(path, import.meta.url), 'utf8');
const config = JSON.parse(await read('./cydoc.config.json'));
// Application-owned shell; keep CyDoc's classic-script bootstrap and reader root.
await copyFile(new URL('./reader.html', import.meta.url), new URL('../Documentation/Documentation.html', import.meta.url));
await copyFile(new URL('./AgentGuide.md', import.meta.url), new URL('../Documentation/AgentGuide.md', import.meta.url));
const cmake = await read('../CMakeLists.txt');
assert.equal(config.version, cmake.match(/^project\(CyMCPHub VERSION (\S+) /m)?.[1]);
const data = '../Documentation/DocData';
const manifest = JSON.parse(await read(data + '/manifest.json'));
const report = JSON.parse(await read(data + '/translation-report.json'));
const compatibility = JSON.parse(await read('./compatibility.json'));
const provenance = JSON.parse(await read('./vendor/provenance.json'));
const pkg = JSON.parse(await read('./package.json'));
const installed = JSON.parse(await read('./node_modules/cydoc/package.json'));
assert.equal(installed.version, provenance.version);
assert.equal(pkg.devDependencies.cydoc, 'file:vendor/' + provenance.archive);
const archive = await readFile(new URL('./vendor/' + provenance.archive, import.meta.url));
assert.equal(createHash('sha256').update(archive).digest('hex'), provenance.sha256, 'CyDoc archive integrity');
assert.deepEqual(manifest.locales.map(locale => locale.code).sort(), ['en', 'fr']);
assert.equal(manifest.defaultLocale, 'en');
for (const key of ['missing', 'outdated', 'untracked']) assert.equal(report[key].length, 0, key);
for (const id of new Set(manifest.pages.map(page => page.id))) {
    const pages = manifest.pages.filter(page => page.id === id);
    assert.deepEqual(pages.map(page => page.locale).sort(), ['en', 'fr'], id);
    const anchors = page => page.headings.map(heading => heading.id).sort();
    assert.deepEqual(anchors(pages[0]), anchors(pages[1]), id);
    for (const key of ['parent', 'previous', 'next', 'kind']) assert.equal(pages[0][key], pages[1][key], id + ': ' + key);
    const mediaIds = page => [...page.html.matchAll(/data-cydoc-id="([^"]+)"/g)].map(match => match[1]).sort();
    assert.deepEqual(mediaIds(pages[0]), mediaIds(pages[1]), id + ': media IDs');
    for (const page of pages) {
        assert.equal(page.kind, 'guide', id + ': illustrated guides stay in guide search');
        assert.ok(page.searchSections?.length, id + ': section search destinations');
        assert.ok(!/Documentation integration notes for coding assistants/.test(page.text));
        assert.ok(!page.html.includes('DocAI.md'));
    }
}
for (const [id, anchors] of Object.entries(compatibility)) {
    for (const locale of ['en', 'fr']) {
        const page = manifest.pages.find(page => page.id === id && page.locale === locale);
        assert.ok(page, locale + ': preserved page ' + id);
        for (const anchor of anchors) assert.ok(page.headings.some(heading => heading.id === anchor) || page.anchors?.includes(anchor), `${locale}/${id}/${anchor}`);
    }
}
for (const locale of ['en', 'fr']) {
    const readme = await read(locale === 'en' ? '../README.md' : '../README.fr.md');
    for (const match of readme.matchAll(/Documentation\/Documentation\.html#\/([^\s"<>)]*)/g)) {
        const [language, id, anchor] = match[1].split('/').map(decodeURIComponent);
        assert.equal(language, locale, 'README help locale');
        const page = manifest.pages.find(page => page.id === id && page.locale === language);
        assert.ok(page, 'README destination: ' + match[0]);
        if (anchor) assert.ok(page.headings.some(heading => heading.id === anchor), match[0]);
    }
}
const entry = await read('../Documentation/Documentation.html');
assert.ok(!/<script[^>]+type=["']module/.test(entry), 'classic-script file bootstrap');
for (const match of entry.matchAll(/(?:src|href)="([^"]+)"/g)) {
    assert.ok(!/^(https?:)?\/\//.test(match[1]), 'local runtime dependency: ' + match[1]);
    if (!match[1].startsWith('#')) await access(new URL('../Documentation/' + match[1], import.meta.url));
}
for (const module of config.modules) await access(new URL(data + '/media-' + module + '.js', import.meta.url));
const service = await read('../src/hub_service.cpp');
const toolNames = Array.from(service.matchAll(/^\s*add\(\{"([^"]+)"/gm), match => match[1]);
assert.ok(toolNames.length > 0);
for (const locale of ['en', 'fr']) {
    const reference = await read('./manual/' + locale + '/mcp.md');
    for (const name of toolNames) assert.ok(reference.includes('`' + name + '`'), locale + ': ' + name);
}
await copyFile(new URL('./vendor/LICENSE', import.meta.url), new URL(data + '/CyDoc.LICENSE.txt', import.meta.url));
console.log('Verified CyDoc archive, application version, EN/FR navigation, stable routes, README help links, local runtime and public MCP tools.');

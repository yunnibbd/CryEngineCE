import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { setImmediate } from 'node:timers/promises';
import test from 'node:test';
import { runInNewContext } from 'node:vm';

test('assembles out-of-order chunks and keeps on-demand fonts across level changes', async () => {
	const manifest = {
		version: 1, residentBudget: 14, startup: 'boot',
		launchArguments: ['-devmode'],
		levels: { 'levels/one': 'one', 'levels/two': 'two' },
		fontResources: [{ path: 'assets/fonts/ja.ttf', locales: ['ja'], coverage: [0x3040, 0x3100], deferred: true }],
		onDemandChineseFont: 'engine/fonts/notosanssc-regular.ttf',
		groups: {
			boot: { assets: ['boot.pak'] },
			shared: { dependencies: ['boot'], assets: ['shared.pak'] },
			one: { dependencies: ['shared'], assets: ['one.pak'] },
			two: { dependencies: ['shared'], assets: ['two.pak'] }
		},
		files: {}
	};
	for (const [index, [file, bytes]] of Object.entries({ boot: 2, shared: 2, two: 6 }).entries()) {
		manifest.files[file + '.pak'] = { bytes, chunks: [{ bytes, sha256: String(index).repeat(64) }] };
	}
	manifest.files['one.pak'] = {
		bytes: 8,
		chunks: Array.from({ length: 8 }, (_, index) => ({ bytes: 1, sha256: 'f'.repeat(63) + index }))
	};
	const japanese = manifest.fontResources[0].path;
	const chinese = manifest.onDemandChineseFont;
	for (const [index, path] of [japanese, chinese].entries())
		manifest.files[path] = { bytes: 1, chunks: [{ bytes: 1, sha256: String(index + 3).repeat(64) }] };

	const files = new Set(), requests = new Map(), openArchives = new Set();
	const contents = new Map(), writeOrder = [], metadata = new Map();
	const fs = {
		mkdirTree() {}, chdir() {}, mount() {}, symlink() {}, close() {},
		writeFile(path, data) { metadata.set(path, data); },
		syncfs(populate, done) { done(); },
		open(path) { files.add(path); return { fd: path }; },
		ftruncate(path, size) { contents.set(path, new Uint8Array(size)); },
		write(stream, data, start, length, offset) {
			const pak = contents.get(stream.fd);
			if (pak) {
				pak.set(data.subarray(start, start + length), offset);
				writeOrder.push(offset);
			}
			return length;
		},
		rename(from, to) {
			files.delete(from); files.add(to);
			if (contents.has(from)) {
				contents.set(to, contents.get(from));
				contents.delete(from);
			}
		},
		analyzePath(path) { return { exists: files.has(path) }; },
		unlink(path) { contents.delete(path); assert.ok(files.delete(path)); }
	};
	class Worker {
		addEventListener(type, callback) { this[type] = callback; }
		postMessage({ id, sha256, size }) {
			requests.set(sha256, (requests.get(sha256) || 0) + 1);
			const bytes = new Uint8Array(size);
			if (sha256.startsWith('f')) bytes.fill(Number(sha256.at(-1)) + 1);
			const deliver = () => this.message({ data: { id, buffer: bytes.buffer } });
			if (bytes[0] === 1) setImmediate().then(deliver);
			else queueMicrotask(deliver);
		}
	}
	const existingArguments = ['-skipinput'];
	const Module = {
		arguments: existingArguments,
		ccall(name, result, types, [path]) {
			assert.equal(name, 'CryWebCloseLevelPak');
			return !openArchives.has(path);
		}
	};
	const preload = await readFile(new URL('../../../Code/Launcher/WebLauncher/Preload.js', import.meta.url), 'utf8');
	let serial = 0;
	await new Promise((resolve, reject) => {
		runInNewContext(preload, {
			Module, Worker, FS: fs, IDBFS: {}, URL, console, performance,
			crypto: { randomUUID: () => String(++serial) },
			document: { baseURI: 'https://localhost/game/' },
			fetch: async () => ({ ok: true, json: async () => manifest }),
			addRunDependency() {}, removeRunDependency: resolve, abort: reject
		});
		Module.preRun[0]();
	});
	assert.strictEqual(Module.arguments, existingArguments);
	assert.deepEqual(existingArguments, ['-devmode', '-skipinput']);
	const catalog = JSON.parse(metadata.get('/game/.cry-web-fonts.json'));
	assert.deepEqual(catalog.fonts.map(font => font.path), [japanese, chinese]);
	assert.equal(requests.size, 1);
	assert.equal(Module.prepareWebFont(0, false), 0);
	assert.equal(Module.prepareWebFont(0, true), 0);
	assert.equal(Module.prepareWebFont(0, true), 0);
	assert.equal(Module.prepareChineseFont(true), false);
	await setImmediate();
	assert.equal(Module.prepareWebFont(0, false), 1);
	assert.equal(Module.prepareChineseFont(false), true);
	async function load(level) {
		const path = 'levels/' + level;
		assert.equal(Module.prepareLevelAssets(path, true), 1);
		for (let i = 0; i < 10; ++i) {
			await setImmediate();
			if (Module.prepareLevelAssets(path, false) === 0) return;
		}
		assert.fail('Level did not become ready');
	}
	await load('one');
	assert.deepEqual([...contents.get('/game/one.pak')], [1, 2, 3, 4, 5, 6, 7, 8]);
	assert.equal(writeOrder[0], 1);
	assert.equal(Module.prepareLevelAssets('levels/two', true), 2);
	openArchives.add('/game/one.pak');
	assert.equal(Module.releaseLevelAssets('levels/one'), false);
	assert.ok(files.has('/game/one.pak'));
	openArchives.clear();
	assert.equal(Module.releaseLevelAssets('levels/one'), true);
	await load('two');
	assert.ok(!files.has('/game/one.pak'));
	assert.equal(Module.prepareLevelAssets('levels/one', true), 2);
	assert.equal(Module.releaseLevelAssets('levels/two'), true);
	await load('one');
	const downloads = file => requests.get(manifest.files[file].chunks[0].sha256);
	assert.equal(downloads('shared.pak'), 1);
	assert.equal(downloads('one.pak'), 2);
	assert.equal(downloads(japanese), 1);
	assert.equal(downloads(chinese), 1);
	assert.equal(Module.releaseLevelAssets('levels/one'), true);
	assert.deepEqual([...files].sort(), [`/game/${japanese}`, '/game/boot.pak', `/game/${chinese}`].sort());
});

import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { setImmediate } from 'node:timers/promises';
import test from 'node:test';
import { runInNewContext } from 'node:vm';

test('switches levels within one level’s resident budget and waits for open CryPak handles', async () => {
	const manifest = {
		version: 1, residentBudget: 10, startup: 'boot',
		levels: { 'levels/one': 'one', 'levels/two': 'two' },
		groups: {
			boot: { assets: ['boot.pak'] },
			shared: { dependencies: ['boot'], assets: ['shared.pak'] },
			one: { dependencies: ['shared'], assets: ['one.pak'] },
			two: { dependencies: ['shared'], assets: ['two.pak'] }
		},
		files: {}
	};
	for (const [index, [file, bytes]] of Object.entries({ boot: 2, shared: 2, one: 6, two: 6 }).entries()) {
		manifest.files[file + '.pak'] = { bytes, chunks: [{ bytes, sha256: String(index).repeat(64) }] };
	}

	const files = new Set(), requests = new Map(), openArchives = new Set();
	const fs = {
		mkdirTree() {}, chdir() {}, writeFile() {}, mount() {}, symlink() {}, close() {},
		syncfs(populate, done) { done(); },
		open(path) { files.add(path); return {}; },
		write(stream, data) { return data.length; },
		rename(from, to) { files.delete(from); files.add(to); },
		analyzePath(path) { return { exists: files.has(path) }; },
		unlink(path) { assert.ok(files.delete(path)); }
	};
	class Worker {
		addEventListener(type, callback) { this[type] = callback; }
		postMessage({ id, sha256, size }) {
			requests.set(sha256, (requests.get(sha256) || 0) + 1);
			queueMicrotask(() => this.message({ data: { id, buffer: new ArrayBuffer(size) } }));
		}
	}
	const Module = {
		ccall(name, result, types, [path]) {
			assert.equal(name, 'CryWebCloseLevelPak');
			return !openArchives.has(path);
		}
	};
	const preload = await readFile(new URL('../../../Code/Launcher/WebLauncher/Preload.js', import.meta.url), 'utf8');
	let serial = 0;
	await new Promise((resolve, reject) => {
		runInNewContext(preload, {
			Module, Worker, FS: fs, IDBFS: {}, URL, console, arguments_: [],
			crypto: { randomUUID: () => String(++serial) },
			document: { baseURI: 'https://localhost/game/' },
			fetch: async () => ({ ok: true, json: async () => manifest }),
			addRunDependency() {}, removeRunDependency: resolve, abort: reject
		});
		Module.preRun[0]();
	});
	async function load(level) {
		const path = 'levels/' + level;
		assert.equal(Module.prepareLevelAssets(path, true), 1);
		await setImmediate();
		assert.equal(Module.prepareLevelAssets(path, false), 0);
	}
	await load('one');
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
	assert.equal(Module.releaseLevelAssets('levels/one'), true);
	assert.deepEqual([...files], ['/game/boot.pak']);
});

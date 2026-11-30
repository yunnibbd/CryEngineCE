import assert from 'node:assert/strict';
import { createHash, webcrypto } from 'node:crypto';
import { readFile } from 'node:fs/promises';
import test from 'node:test';
import { runInNewContext } from 'node:vm';

const script = await readFile(new URL('../../../Code/Launcher/WebLauncher/AssetWorker.js', import.meta.url), 'utf8');

test('delivers verified data while a cache write is blocked and reuses it after reopening', { timeout: 5000 }, async () => {
	const entries = new Map(), requests = [], messages = [], timers = [];
	const data = Buffer.from('verified pak chunk');
	const cacheName = 'cry-web-chunks:/game/';
	const firstUrl = 'https://localhost/game/assets/one';
	const secondUrl = 'https://localhost/game/assets/two';
	let beginWrite, finishWrite, writes = 0;
	const started = new Promise(resolve => { beginWrite = resolve; });
	const blocked = new Promise(resolve => { finishWrite = resolve; });
	const cache = {
		keys: async () => [...entries.keys()].map(url => ({ url })),
		match: async url => entries.has(url) ? new Response(entries.get(url)) : undefined,
		async put(url, response) {
			++writes;
			beginWrite();
			await blocked;
			entries.set(url, await response.arrayBuffer());
		}
	};

	function startWorker() {
		let receive;
		runInNewContext(script, {
			Blob, Response, crypto: webcrypto,
			caches: { open: async () => cache },
			navigator: { locks: { request: async (name, write) => {
				assert.equal(name, cacheName);
				await write();
			} } },
			setTimeout: run => timers.push(run),
			fetch: async (url, options) => {
				if (options?.cache !== 'only-if-cached')
					requests.push(url);
				else
					assert.equal(options.mode, 'same-origin');
				return new Response(data);
			},
			self: {
				addEventListener(type, handler) { receive = handler; },
				postMessage(message, transfer) { messages.push(structuredClone(message, { transfer })); }
			}
		});
		return async (id, url, content = data) => {
			const sha256 = createHash('sha256').update(content).digest('hex');
			await receive({ data: { id, url, size: content.length, sha256, cacheName } });
			return messages.shift();
		};
	}

	const read = startWorker();
	assert.deepEqual(Buffer.from((await read(1, firstUrl)).buffer), data);
	const write = timers.shift()();
	await started;
	assert.equal(entries.size, 0);
	assert.deepEqual(Buffer.from((await read(2, secondUrl)).buffer), data);
	assert.equal(writes, 1);
	const rejected = await read(3, 'https://localhost/game/assets/bad', Buffer.from('untrusted payload!'));
	assert.match(rejected.error, /hash does not match/);
	const oversized = await read(4, 'https://localhost/game/assets/oversized', Buffer.from('short'));
	assert.match(oversized.error, /exceeds its expected length/);
	finishWrite();
	await write;
	await timers.shift()();
	assert.deepEqual([...entries.keys()], [firstUrl, secondUrl]);

	const reopen = startWorker();
	assert.deepEqual(Buffer.from((await reopen(5, firstUrl)).buffer), data);
	assert.deepEqual(Buffer.from((await reopen(6, secondUrl)).buffer), data);
	assert.equal(requests.length, 4);
	assert.equal(timers.length, 0);
});

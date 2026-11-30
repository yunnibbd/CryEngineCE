const maxChunkSize = 8 * 1024 * 1024;
const maxCachedChunks = 192; // At most 1.5 GiB per deployment.
const maxPendingCacheBytes = 384 * 1024 * 1024;
const cacheWriteBatchSize = 8;
const cacheWrites = [];
let pendingCacheBytes = 0;
let cacheWriterActive = false;
let chunkCache;

async function readSizedChunk(stream, size) {
	const data = new Uint8Array(size);
	let offset = 0;
	for await (const bytes of stream) {
		if (bytes.byteLength > size - offset)
			throw new Error('Chunk exceeds its expected length');
		data.set(bytes, offset);
		offset += bytes.byteLength;
	}
	if (offset !== size)
		throw new Error('Unexpected chunk length');
	return data.buffer;
}

async function readVerifiedPayload(response, transferSize, sha256) {
	const payload = await readSizedChunk(response.body, transferSize);
	const hash = await crypto.subtle.digest('SHA-256', payload);
	const digest = Array.from(new Uint8Array(hash), value => value.toString(16).padStart(2, '0')).join('');
	if (digest !== sha256)
		throw new Error('Chunk hash does not match the package manifest');
	return payload;
}

async function openChunkCache(name) {
	if (name && navigator.locks) {
		try {
			// Each worker serves one deployment. Avoid disk reads for misses during a cold load.
			chunkCache ??= caches.open(name).then(async cache => {
				const knownChunks = new Set((await cache.keys()).map(key => key.url));
				return { name, cache, knownChunks, emptyAtOpen: knownChunks.size === 0 };
			});
			return await chunkCache;
		}
		catch { /* The browser can disable persistent storage. */ }
	}
}

async function loadChunk(url, transferSize, sha256, cacheName) {
	const storage = await openChunkCache(cacheName);
	if (storage?.knownChunks.has(url)) {
		try {
			const cached = await storage.cache.match(url);
			if (cached)
				return { payload: await readVerifiedPayload(cached, transferSize, sha256) };
		} catch { /* Re-fetch entries that cannot be read or verified. */ }
		storage.knownChunks.delete(url);
	}
	const keepPayload = storage && pendingCacheBytes + transferSize <= maxPendingCacheBytes;
	if (keepPayload)
		pendingCacheBytes += transferSize;
	try {
		// When the queue is full, let the browser keep the response in its HTTP cache.
		const response = await fetch(url, keepPayload && storage.emptyAtOpen ? { cache: 'no-store' } : undefined);
		if (!response.ok)
			throw new Error('Download failed (' + response.status + ')');
		return { payload: await readVerifiedPayload(response, transferSize, sha256), storage, keepPayload };
	} catch (error) {
		if (keepPayload)
			pendingCacheBytes -= transferSize;
		throw error;
	}
}

async function writeCacheBatch(storage) {
	const { cache, name, knownChunks } = storage;
	const batch = cacheWrites.splice(0, cacheWriteBatchSize);
	try {
		await navigator.locks.request(name, async () => {
			const keys = new Set((await cache.keys()).map(key => key.url));
			for (const write of batch) {
				const { url, transferSize, sha256 } = write;
				let { payload } = write;
				if (!payload) {
					const response = await fetch(url, { cache: 'only-if-cached', mode: 'same-origin' });
					if (!response.ok)
						continue;
					payload = await readVerifiedPayload(response, transferSize, sha256);
				}
				while (keys.size >= maxCachedChunks && !keys.has(url)) {
					const oldest = keys.values().next().value;
					await cache.delete(oldest);
					keys.delete(oldest);
					knownChunks.delete(oldest);
				}
				await cache.put(url, new Response(payload));
				keys.delete(url);
				keys.add(url);
				knownChunks.add(url);
				releasePendingWrite(write);
			}
		});
	} catch { /* Storage limits must not interrupt loading. */ }
	batch.forEach(releasePendingWrite);
	if (cacheWrites.length)
		setTimeout(() => writeCacheBatch(storage), 0);
	else
		cacheWriterActive = false;
}

function releasePendingWrite(write) {
	if (write.payload) {
		pendingCacheBytes -= write.payload.byteLength;
		write.payload = undefined;
	}
}

function queueCacheWrite(storage, write) {
	if (cacheWrites.length >= maxCachedChunks) {
		releasePendingWrite(write);
		return;
	}
	cacheWrites.push(write);
	if (!cacheWriterActive) {
		cacheWriterActive = true;
		setTimeout(() => writeCacheBatch(storage), 0);
	}
}

self.addEventListener('message', async event => {
	const { id, url, size, sha256, codec = 'raw', transferSize = size, cacheName } = event.data;
	let chunk;
	try {
		if (!Number.isSafeInteger(size) || size <= 0 || size > maxChunkSize ||
			!Number.isSafeInteger(transferSize) || transferSize <= 0 || transferSize > maxChunkSize)
			throw new Error('Invalid chunk length in the package manifest');
		if (codec !== 'raw' && codec !== 'deflate')
			throw new Error('Unsupported chunk compression ' + codec);
		if (codec === 'raw' && transferSize !== size)
			throw new Error('Raw chunk length does not match its transfer length');
		chunk = await loadChunk(url, transferSize, sha256, cacheName);
		const { payload, storage, keepPayload } = chunk;
		let buffer = payload;
		if (codec === 'deflate')
			buffer = await readSizedChunk(new Blob([payload]).stream().pipeThrough(new DecompressionStream('deflate')), size);
		else if (keepPayload)
			buffer = payload.slice(0); // Transfer the copy and retain the verified payload for the writer.
		self.postMessage({ id, buffer }, [buffer]);
		if (storage)
			queueCacheWrite(storage, { url, transferSize, sha256, payload: keepPayload ? payload : undefined });
	} catch (error) {
		if (chunk?.keepPayload)
			pendingCacheBytes -= transferSize;
		self.postMessage({ id, error: error.message });
	}
});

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

self.addEventListener('message', async event => {
	const { id, url, size, sha256, codec = 'raw', transferSize = size } = event.data;
	try {
		const maxChunkSize = 8 * 1024 * 1024;
		if (!Number.isSafeInteger(size) || size <= 0 || size > maxChunkSize ||
			!Number.isSafeInteger(transferSize) || transferSize <= 0 || transferSize > maxChunkSize)
			throw new Error('Invalid chunk length in the package manifest');
		if (codec !== 'raw' && codec !== 'deflate')
			throw new Error('Unsupported chunk compression ' + codec);
		const response = await fetch(url);
		if (!response.ok)
			throw new Error('Download failed (' + response.status + ')');
		if (codec === 'raw' && transferSize !== size)
			throw new Error('Raw chunk length does not match its transfer length');
		const payload = await readSizedChunk(response.body, transferSize);
		const hash = await crypto.subtle.digest('SHA-256', payload);
		const digest = Array.from(new Uint8Array(hash), value => value.toString(16).padStart(2, '0')).join('');
		if (digest !== sha256)
			throw new Error('Chunk hash does not match the package manifest');
		const buffer = codec === 'deflate' ?
			await readSizedChunk(new Blob([payload]).stream().pipeThrough(new DecompressionStream('deflate')), size) : payload;
		self.postMessage({ id, buffer }, [buffer]);
	} catch (error) {
		self.postMessage({ id, error: error.message });
	}
});

self.addEventListener('message', async event => {
	const { id, url, size, sha256 } = event.data;
	try {
		const response = await fetch(url);
		if (!response.ok)
			throw new Error('Download failed (' + response.status + ')');
		const buffer = await response.arrayBuffer();
		if (buffer.byteLength !== size)
			throw new Error('Unexpected chunk length');
		const hash = await crypto.subtle.digest('SHA-256', buffer);
		const digest = Array.from(new Uint8Array(hash), value => value.toString(16).padStart(2, '0')).join('');
		if (digest !== sha256)
			throw new Error('Chunk hash does not match the package manifest');
		self.postMessage({ id, buffer }, [buffer]);
	} catch (error) {
		self.postMessage({ id, error: error.message });
	}
});

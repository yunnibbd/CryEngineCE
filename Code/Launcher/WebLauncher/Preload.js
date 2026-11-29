Module['preRun'] = Module['preRun'] || [];
Module['preRun'].push(() => {
	const dependency = 'cry-web-packages';
	const gameRoot = '/game';
	const manifestUrl = new URL('packages.json', document.baseURI);
	const files = new Map();
	const groups = new Map();
	const levelStates = new Map();
	const downloads = new Map();
	let worker;
	let nextChunkId = 0;
	let residentBytes = 0;
	let manifest;

	async function fetchChecked(url) {
		const response = await fetch(url);
		if (!response.ok)
			throw new Error('Download failed for ' + url.pathname + ' (' + response.status + ')');
		return response;
	}

	function readChunk(chunk) {
		if (!worker) {
			worker = new Worker(new URL('AssetWorker.js', manifestUrl));
			worker.addEventListener('message', event => {
				const { id, buffer, error } = event.data;
				const download = downloads.get(id);
				if (!download)
					return;
				downloads.delete(id);
				if (error)
					download.reject(new Error(error));
				else
					download.resolve(new Uint8Array(buffer));
			});
			worker.addEventListener('error', event => {
				for (const download of downloads.values())
					download.reject(new Error(event.message || 'Asset worker stopped'));
				downloads.clear();
				worker.terminate();
				worker = null;
			});
		}
		return new Promise((resolve, reject) => {
			const id = ++nextChunkId;
			downloads.set(id, { resolve, reject });
			worker.postMessage({ id, url: new URL('assets/' + chunk.sha256, manifestUrl).href,
				size: chunk.bytes, sha256: chunk.sha256, codec: chunk.codec ?? 'raw',
				transferSize: chunk.transferBytes ?? chunk.bytes });
		});
	}

	function restoreProfile() {
		const profile = '/.cry-web-profiles/' + encodeURIComponent(new URL('.', manifestUrl).pathname);
		FS.mkdirTree(profile);
		FS.mount(IDBFS, { autoPersist: true }, profile);
		FS.symlink(profile, '/user');
		return new Promise((resolve, reject) => {
			FS.syncfs(true, error => error ? reject(error) : resolve());
		});
	}

	function prepareFile(path) {
		if (!files.has(path)) {
			files.set(path, (async () => {
				const file = manifest.files[path];
				const canonical = path.toLowerCase();
				const parts = canonical.split('/');
				if (!file || path.includes('\\') || parts[0] === 'user' || parts[0].startsWith('.cry-web-')
					|| parts.some(part => !part || part === '.' || part === '..'))
					throw new Error('Invalid resource path ' + path);
				if (!Number.isSafeInteger(file.bytes) || file.bytes < 0 || residentBytes + file.bytes > manifest.residentBudget)
					throw new Error('Resident resource budget exceeded while loading ' + path);

				// CryPak's physical paths use the cooked asset name in lowercase.
				const destination = gameRoot + '/' + canonical;
				FS.mkdirTree('/.cry-web-download');
				const temporary = '/.cry-web-download/' + crypto.randomUUID();
				const stream = FS.open(temporary, 'w');
				residentBytes += file.bytes;
				let offset = 0;
				try {
					for (const chunk of file.chunks) {
						if (!/^[0-9a-f]{64}$/.test(chunk.sha256))
							throw new Error('Invalid chunk identifier for ' + path);
						if (!Number.isSafeInteger(chunk.bytes) || chunk.bytes <= 0 || chunk.bytes > file.bytes - offset)
							throw new Error('Invalid chunk length for ' + path);
						const bytes = await readChunk(chunk).catch(error => {
							throw new Error('Loading ' + path + ' failed. ' + error.message);
						});
						const written = FS.write(stream, bytes, 0, bytes.length, offset, file.chunks.length === 1);
						if (written !== bytes.length)
							throw new Error('Unable to store ' + path);
						offset += written;
					}
					if (offset !== file.bytes)
						throw new Error('Resource length mismatch for ' + path);
					FS.mkdirTree(destination.substring(0, destination.lastIndexOf('/')) || '/');
					FS.rename(temporary, destination);
				} catch (error) {
					residentBytes -= file.bytes;
					throw error;
				} finally {
					FS.close(stream);
					if (FS.analyzePath(temporary).exists)
						FS.unlink(temporary);
				}
			})().catch(error => {
				files.delete(path);
				throw error;
			}));
		}
		return files.get(path);
	}

	function prepareGroup(name) {
		if (!groups.has(name)) {
			groups.set(name, (async () => {
				const group = manifest.groups[name];
				if (!group)
					throw new Error('Unknown resource group ' + name);
				for (const dependencyName of group.dependencies || [])
					await prepareGroup(dependencyName);
				for (const path of group.assets)
					await prepareFile(path);
			})().catch(error => {
				groups.delete(name);
				throw error;
			}));
		}
		return groups.get(name);
	}

	function prepareLevel(path, start) {
		const folder = path.toLowerCase().replace(/^\/game\//, '');
		const group = manifest.levels && Object.hasOwn(manifest.levels, folder) && manifest.levels[folder];
		if (!group)
			return 0;

		const state = levelStates.get(folder);
		if (state === 0 || state === 1 || !start)
			return state ?? -1;

		levelStates.set(folder, 1);
		prepareGroup(group).then(() => {
			levelStates.set(folder, 0);
		}).catch(error => {
			console.error(error);
			levelStates.set(folder, -1);
		});
		return 1;
	}

	addRunDependency(dependency);
	(async () => {
		manifest = await (await fetchChecked(manifestUrl)).json();
		if (manifest.version !== 1)
			throw new Error('Unsupported CryEngine web package version');
		arguments_.unshift(...(manifest.launchArguments || []));
		Module['prepareAssetGroup'] = prepareGroup;
		Module['prepareLevelAssets'] = prepareLevel;
		await Promise.all([restoreProfile(), prepareGroup(manifest.startup)]);
		FS.writeFile(gameRoot + '/.cry-web-levels.json', JSON.stringify({ levels: Object.keys(manifest.levels || {}) }));
		FS.chdir(gameRoot);
		removeRunDependency(dependency);
	})().catch(error => {
		if (Module['setStatus'])
			Module['setStatus'](error.message);
		abort(error.message);
	});
});

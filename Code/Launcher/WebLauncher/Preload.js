if (typeof document !== 'undefined' && document.querySelector('meta[name="cry-web-physics-worker"]')
	&& (!globalThis.crossOriginIsolated || typeof SharedArrayBuffer !== 'function')) {
	const message = 'This build uses a physics worker. Serve it with COOP same-origin and COEP require-corp.';
	Module['setStatus'](message);
	throw new Error(message);
}

Module['arguments'] = Module['arguments'] || [];
Module['preRun'] = Module['preRun'] || [];
Module['preRun'].push(() => {
	if (typeof document === 'undefined')
		return;

	const dependency = 'cry-web-packages';
	const gameRoot = '/game';
	const packageRoot = new URL('.', document.baseURI);
	const manifestUrl = new URL(Module['cryPackageManifest'] || 'packages.json', packageRoot);
	const files = new Map();
	const groups = new Map();
	const pinnedGroups = new Set();
	const fontResources = [];
	let activeLevel = '', nextLevel = '', levelState = -1;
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
			worker = new Worker(new URL(Module['cryAssetWorker'] || 'AssetWorker.js', packageRoot));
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
			worker.postMessage({ id, url: new URL('assets/' + chunk.sha256, packageRoot).href,
				size: chunk.bytes, sha256: chunk.sha256, codec: chunk.codec ?? 'raw',
				transferSize: chunk.transferBytes ?? chunk.bytes,
				cacheName: manifest.cacheChunks ? 'cry-web-chunks:' + packageRoot.pathname : undefined });
		});
	}

	function restoreProfile() {
		const profile = '/.cry-web-profiles/' + encodeURIComponent(packageRoot.pathname);
		FS.mkdirTree(profile);
		FS.mount(IDBFS, { autoPersist: true }, profile);
		FS.symlink(profile, '/user');
		return new Promise((resolve, reject) => {
			FS.syncfs(true, error => error ? reject(error) : resolve());
		});
	}

	Module['recoverGraphics'] = () => {
		const key = 'cry-last-device-loss:' + location.pathname;
		const restart = () => location.reload();
		// A permanently unavailable adapter must not send the browser into a reload loop.
		let retry = false;
		try {
			retry = Date.now() - Number(sessionStorage.getItem(key)) > 60000;
			sessionStorage.setItem(key, String(Date.now()));
		} catch (_) {}
		const button = document.getElementById('restart');
		const offerRestart = () => {
			Module['setStatus']('Graphics device lost. Restart to continue.');
			button.hidden = false;
			button.onclick = restart;
		};
		const timer = setTimeout(offerRestart, 5000);
		FS.syncfs(false, error => {
			clearTimeout(timer);
			if (error || !retry)
				offerRestart();
			else
				restart();
		});
	};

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
				let nextChunk = 0, offset = 0, failed = false;
				try {
					// Avoid growing and copying large MEMFS pak buffers for every downloaded chunk.
					if (file.chunks.length > 1)
						FS.ftruncate(stream.fd, file.bytes);
					const loadChunks = async () => {
						try {
							while (!failed && nextChunk < file.chunks.length) {
								const chunk = file.chunks[nextChunk++];
								if (!/^[0-9a-f]{64}$/.test(chunk.sha256))
									throw new Error('Invalid chunk identifier for ' + path);
								if (!Number.isSafeInteger(chunk.bytes) || chunk.bytes <= 0 || chunk.bytes > file.bytes - offset)
									throw new Error('Invalid chunk length for ' + path);
								// Reserve each offset before the read. Responses may arrive out of order.
								const chunkOffset = offset;
								offset += chunk.bytes;
								const bytes = await readChunk(chunk);
								if (bytes.length !== chunk.bytes || FS.write(stream, bytes, 0, bytes.length, chunkOffset, file.chunks.length === 1) !== chunk.bytes)
									throw new Error('Unable to store ' + path);
							}
						} catch (error) {
							failed = true;
							throw new Error('Loading ' + path + ' failed. ' + error.message);
						}
					};
					// Give large paks more than one outstanding read, even when the rest of the group is ready.
					const readers = file.chunks.length >= 8 ? 3 : 1;
					const results = await Promise.allSettled(Array.from({ length: readers }, loadChunks));
					const failedRead = results.find(result => result.status === 'rejected');
					if (failedRead)
						throw failedRead.reason;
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
				let i = 0;
				const loadFiles = async () => {
					while (i < group.assets.length)
						await prepareFile(group.assets[i++]);
				};
				const results = await Promise.allSettled(Array.from({ length: Math.min(4, group.assets.length) }, loadFiles));
				const failed = results.find(result => result.status === 'rejected');
				if (failed)
					throw failed.reason;
			})().catch(error => {
				groups.delete(name);
				throw error;
			}));
		}
		return groups.get(name);
	}

	function groupFiles(name, keep, visited) {
		if (visited.has(name))
			return;
		visited.add(name);
		const group = manifest.groups[name];
		for (const path of group.assets)
			keep.add(path);
		for (const dependency of group.dependencies || [])
			groupFiles(dependency, keep, visited);
	}

	function releaseLevel(path) {
		const folder = path.toLowerCase().replace(/^\/game\//, '');
		if (folder && folder !== activeLevel)
			return true;
		const keep = new Set(fontResources.map(font => font.path)), visited = new Set();
		for (const group of pinnedGroups)
			groupFiles(group, keep, visited);
		if (nextLevel)
			groupFiles(manifest.levels[nextLevel], keep, visited);

		let released = true;
		for (const name of files.keys()) {
			if (keep.has(name))
				continue;
			const filename = gameRoot + '/' + name.toLowerCase();
			if (!FS.analyzePath(filename).exists)
				continue;
			if (filename.endsWith('.pak') && !Module.ccall('CryWebCloseLevelPak', 'number', ['string'], [filename])) {
				released = false;
				continue;
			}
			FS.unlink(filename);
			files.delete(name);
			residentBytes -= manifest.files[name].bytes;
		}
		for (const name of groups.keys())
			if (!visited.has(name)) groups.delete(name);
		if (released)
			activeLevel = '';
		return released;
	}

	function prepareLevel(path, start) {
		const folder = path.toLowerCase().replace(/^\/game\//, '');
		const group = manifest.levels && Object.hasOwn(manifest.levels, folder) && manifest.levels[folder];
		if (!group || activeLevel === folder)
			return 0;
		if (nextLevel !== folder) {
			if (!start || levelState === 1)
				return -1;
			nextLevel = folder;
			levelState = -1;
		}
		// Native level and streaming handles have to be closed before their MEMFS files go away.
		if (activeLevel)
			return 2;
		if (levelState === 1 || !start)
			return levelState;
		levelState = 1;
		prepareGroup(group).then(() => {
			activeLevel = folder;
			nextLevel = '';
			levelState = 0;
		}).catch(error => {
			console.error(error);
			nextLevel = '';
			levelState = -1;
			releaseLevel('');
		});
		return 1;
	}

	addRunDependency(dependency);
	(async () => {
		manifest = await (await fetchChecked(manifestUrl)).json();
		if (manifest.version !== 1)
			throw new Error('Unsupported CryEngine web package version');
		Module['arguments'].unshift(...(manifest.launchArguments || []));
		pinnedGroups.add(manifest.startup);
		Module['prepareAssetGroup'] = name => {
			pinnedGroups.add(name);
			return prepareGroup(name);
		};
		Module['releaseLevelAssets'] = releaseLevel;
		Module['prepareLevelAssets'] = prepareLevel;
		fontResources.push(...(manifest.fontResources || []));
		let legacyFont = -1;
		if (manifest.onDemandChineseFont) {
			legacyFont = fontResources.findIndex(font => font.path === manifest.onDemandChineseFont);
			if (legacyFont < 0) {
				legacyFont = fontResources.length;
				fontResources.push({ path: manifest.onDemandChineseFont, locales: [], deferred: true,
					coverage: [0x3000, 0x3140, 0x31a0, 0x31c0, 0x3400, 0xa000, 0xf900, 0xfb00,
						0xff01, 0xfff0, 0x20000, 0x32400] });
			}
		}
		if (fontResources.length) {
			const states = fontResources.map(font => ({ ready: !font.deferred, pending: false, retryAfter: 0 }));
			Module['prepareWebFont'] = (index, request) => {
				const state = states[index];
				if (!state)
					return 0;
				if (request && !state.ready && !state.pending && performance.now() >= state.retryAfter) {
					state.pending = true;
					prepareFile(fontResources[index].path).then(() => { state.ready = true; }).catch(error => {
						console.error(error);
						state.retryAfter = performance.now() + 10000;
					}).finally(() => { state.pending = false; });
				}
				return state.ready ? 1 : state.retryAfter > performance.now() ? -1 : 0;
			};
			if (legacyFont >= 0)
				Module['prepareChineseFont'] = request => Module['prepareWebFont'](legacyFont, request) === 1;
		}
		await Promise.all([restoreProfile(), prepareGroup(manifest.startup)]);
		FS.writeFile(gameRoot + '/.cry-web-levels.json', JSON.stringify({ levels: Object.keys(manifest.levels || {}) }));
		if (fontResources.length)
			FS.writeFile(gameRoot + '/.cry-web-fonts.json', JSON.stringify({ fonts: fontResources }));
		FS.chdir(gameRoot);
		removeRunDependency(dependency);
	})().catch(error => {
		if (Module['setStatus'])
			Module['setStatus'](error.message);
		abort(error.message);
	});
});

import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import test from 'node:test';
import { runInNewContext } from 'node:vm';

const script = readFileSync(new URL('../../../Code/Launcher/WebLauncher/BrowserInput.js', import.meta.url), 'utf8');

test('coalesces mouse lock requests and restores the hint after unlocking or rejection', () => {
	const hint = { hidden: true };
	const document = Object.assign(new EventTarget(), {
		getElementById: () => hint,
		hasFocus: () => true,
		pointerLockElement: null,
	});
	const canvas = new EventTarget();
	let requests = 0;
	const captures = [];
	canvas.requestPointerLock = () => {
		++requests;
		return Promise.resolve();
	};
	const Module = {
		canvas,
		_CryWebMouseCapture(enabled) {
			captures.push(enabled);
			// SDL may request a lock both when relative mode is enabled and when it handles the click.
			if (enabled) {
				const request = canvas.requestPointerLock();
				assert.equal(canvas.requestPointerLock(), request);
			}
		},
	};
	runInNewContext(script, { Module, document, window: new EventTarget() });

	canvas.dispatchEvent(new Event('mousedown'));
	assert.equal(requests, 0);
	assert.equal(hint.hidden, true);
	Module.cryUpdateInput(true, false);
	assert.equal(hint.hidden, false);
	canvas.dispatchEvent(new Event('mousedown'));
	assert.equal(requests, 1);

	document.pointerLockElement = canvas;
	document.dispatchEvent(new Event('pointerlockchange'));
	assert.equal(hint.hidden, true);
	document.pointerLockElement = null;
	document.dispatchEvent(new Event('pointerlockchange'));
	assert.equal(hint.hidden, false);
	assert.deepEqual(captures, [1, 0]);

	canvas.dispatchEvent(new Event('mousedown'));
	assert.equal(requests, 2);
	document.dispatchEvent(new Event('pointerlockerror'));
	assert.equal(hint.hidden, false);
	canvas.dispatchEvent(new Event('mousedown'));
	assert.equal(requests, 3);
});

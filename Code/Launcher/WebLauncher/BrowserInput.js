(() => {
	const canvas = Module['canvas'];
	let capture = false;
	let textInput;
	let composing = false;
	let committed = null;
	let focused = document.hasFocus();

	// SDL's Emscripten driver handles pointerlockerror but ignores the returned promise.
	if (canvas.requestPointerLock) {
		const requestPointerLock = canvas.requestPointerLock.bind(canvas);
		canvas.requestPointerLock = options => {
			const request = requestPointerLock(options);
			request?.catch(() => {});
			return request;
		};
	}

	function sendText(text, preedit) {
		if (text.length <= 4096)
			Module['ccall']('CryWebTextInput', null, ['string', 'number'], [text, preedit ? 1 : 0]);
	}

	function createTextInput() {
		const field = document.createElement('textarea');
		field.setAttribute('aria-label', 'Game text input');
		field.setAttribute('autocomplete', 'off');
		field.spellcheck = false;
		field.tabIndex = -1;
		field.className = 'game-text-input';
		field.addEventListener('compositionstart', () => {
			composing = true;
		});
		field.addEventListener('compositionupdate', event => sendText(event.data || '', true));
		field.addEventListener('compositionend', event => {
			if (!composing)
				return;
			composing = false;
			committed = event.data || '';
			sendText(committed, !committed);
			field.value = '';
			setTimeout(() => { committed = null; }, 0);
		});
		field.addEventListener('input', event => {
			if (composing || event.isComposing)
				return;
			const value = event.data ?? field.value;
			if (value && value !== committed)
				sendText(value, false);
			field.value = '';
		});
		field.addEventListener('keydown', event => {
			if (composing || event.isComposing || event.keyCode === 229)
				event.stopPropagation();
			else if (['Enter', 'Tab', 'Escape', 'Backspace', 'Delete', 'Home', 'End'].includes(event.key)
				|| event.key.startsWith('Arrow'))
				event.preventDefault();
		});
		field.addEventListener('blur', () => {
			if (composing)
				sendText('', true);
			composing = false;
			field.value = '';
		});
		document.body.append(field);
		return field;
	}

	Module['cryUpdateInput'] = (lockPointer, textActive, x, y, height) => {
		capture = lockPointer && !textActive;
		if (!capture && document.pointerLockElement === canvas)
			Module['_CryWebMouseCapture'](0);
		if (textActive && focused) {
			textInput ??= createTextInput();
			const bounds = canvas.getBoundingClientRect();
			textInput.style.left = Math.round(bounds.left + x) + 'px';
			textInput.style.top = Math.round(bounds.top + y) + 'px';
			textInput.style.height = Math.max(1, Math.round(height)) + 'px';
			textInput.hidden = false;
			if (document.activeElement !== textInput)
				textInput.focus({ preventScroll: true });
		} else if (textInput && !textInput.hidden) {
			textInput.hidden = true;
			if (focused)
				canvas.focus({ preventScroll: true });
		}
	};

	canvas.addEventListener('contextmenu', event => event.preventDefault());
	canvas.addEventListener('mousedown', () => {
		if (capture && document.pointerLockElement !== canvas)
			Module['_CryWebMouseCapture'](1);
	});
	const releaseCapture = () => {
		if (document.pointerLockElement !== canvas)
			Module['_CryWebMouseCapture']?.(0);
	};
	document.addEventListener('pointerlockchange', releaseCapture);
	document.addEventListener('pointerlockerror', releaseCapture);
	for (const type of ['focus', 'blur']) {
		window.addEventListener(type, () => {
			focused = type === 'focus';
			Module['_CryWebWindowFocus']?.(focused ? 1 : 0);
		});
	}
})();

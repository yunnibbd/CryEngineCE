(() => {
	if (typeof document === 'undefined')
		return;

	const canvas = Module['canvas'];
	const mouseLookHint = document.getElementById('mouse-look-hint');
	let capture = false;
	let pointerLockRequest;
	let textInput;
	let composing = false;
	let committed = null;
	let focused = document.hasFocus();

	// SDL enters relative mode and can request pointer lock again while handling the same click.
	if (canvas.requestPointerLock) {
		const requestPointerLock = canvas.requestPointerLock.bind(canvas);
		canvas.requestPointerLock = options => {
			if (pointerLockRequest)
				return pointerLockRequest.result;
			const result = requestPointerLock(options);
			pointerLockRequest = { result };
			// SDL listens for pointerlockerror and does not await the browser promise.
			result?.catch(() => {});
			return result;
		};
	}

	function sendText(text, preedit) {
		if (text.length <= 4096)
			Module['ccall']('CryWebTextInput', null, ['string', 'number'], [text, preedit ? 1 : 0]);
	}

	function updateMouseLookHint() {
		if (mouseLookHint)
			mouseLookHint.hidden = !capture || document.pointerLockElement === canvas;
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
		const wantsCapture = lockPointer && !textActive;
		if (capture !== wantsCapture) {
			capture = wantsCapture;
			updateMouseLookHint();
		}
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
	const syncPointerLock = () => {
		pointerLockRequest = undefined;
		if (!capture || document.pointerLockElement !== canvas)
			Module['_CryWebMouseCapture']?.(0);
		updateMouseLookHint();
	};
	document.addEventListener('pointerlockchange', syncPointerLock);
	document.addEventListener('pointerlockerror', syncPointerLock);
	for (const type of ['focus', 'blur']) {
		window.addEventListener(type, () => {
			focused = type === 'focus';
			Module['_CryWebWindowFocus']?.(focused ? 1 : 0);
		});
	}
})();

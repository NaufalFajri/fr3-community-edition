/* DirectInput 8 on SDL 3: the keyboard, the mouse and the controllers, as the files of input/pc use them. */
#include <dinput.h>
#include <joystick.h>
#include "platform.h"

#define MOUSE_BUFFER 64
#define MAXIMUM_CONTROLLERS 16
#define OK 0
#define FAILED (-1)

const char GUID_SysKeyboard[16], GUID_SysMouse[16], GUID_ConstantForce[16], IID_IDirectInput8A[16];
const char c_dfDIKeyboard[16], c_dfDIMouse[16], c_dfDIJoystick2[16];

typedef struct
{
	const IDirectInputDevice8Vtbl *vtbl;
	SDL_Joystick *joystick;
	SDL_Gamepad *gamepad;
} DEVICE;

/* DirectInput's codes are the keyboard's own, which SDL doesn't have for all */
static const struct { unsigned char scancode, key; } keys[] =
{
	{SDL_SCANCODE_ESCAPE, DIK_ESCAPE}, {SDL_SCANCODE_1, DIK_1}, {SDL_SCANCODE_2, DIK_2}, {SDL_SCANCODE_3, DIK_3}, {SDL_SCANCODE_4, DIK_4},
	{SDL_SCANCODE_5, DIK_5}, {SDL_SCANCODE_6, DIK_6}, {SDL_SCANCODE_7, DIK_7}, {SDL_SCANCODE_8, DIK_8}, {SDL_SCANCODE_9, DIK_9}, {SDL_SCANCODE_0, DIK_0},
	{SDL_SCANCODE_MINUS, DIK_MINUS}, {SDL_SCANCODE_EQUALS, DIK_EQUALS}, {SDL_SCANCODE_BACKSPACE, DIK_BACK}, {SDL_SCANCODE_TAB, DIK_TAB},
	{SDL_SCANCODE_Q, DIK_Q}, {SDL_SCANCODE_W, DIK_W}, {SDL_SCANCODE_E, DIK_E}, {SDL_SCANCODE_R, DIK_R}, {SDL_SCANCODE_T, DIK_T}, {SDL_SCANCODE_Y, DIK_Y},
	{SDL_SCANCODE_U, DIK_U}, {SDL_SCANCODE_I, DIK_I}, {SDL_SCANCODE_O, DIK_O}, {SDL_SCANCODE_P, DIK_P}, {SDL_SCANCODE_LEFTBRACKET, DIK_LBRACKET},
	{SDL_SCANCODE_RIGHTBRACKET, DIK_RBRACKET}, {SDL_SCANCODE_RETURN, DIK_RETURN}, {SDL_SCANCODE_LCTRL, DIK_LCONTROL}, {SDL_SCANCODE_A, DIK_A},
	{SDL_SCANCODE_S, DIK_S}, {SDL_SCANCODE_D, DIK_D}, {SDL_SCANCODE_F, DIK_F}, {SDL_SCANCODE_G, DIK_G}, {SDL_SCANCODE_H, DIK_H}, {SDL_SCANCODE_J, DIK_J},
	{SDL_SCANCODE_K, DIK_K}, {SDL_SCANCODE_L, DIK_L}, {SDL_SCANCODE_SEMICOLON, DIK_SEMICOLON}, {SDL_SCANCODE_APOSTROPHE, DIK_APOSTROPHE},
	{SDL_SCANCODE_GRAVE, DIK_GRAVE}, {SDL_SCANCODE_LSHIFT, DIK_LSHIFT}, {SDL_SCANCODE_BACKSLASH, DIK_BACKSLASH}, {SDL_SCANCODE_NONUSHASH, DIK_BACKSLASH},
	{SDL_SCANCODE_Z, DIK_Z}, {SDL_SCANCODE_X, DIK_X}, {SDL_SCANCODE_C, DIK_C}, {SDL_SCANCODE_V, DIK_V}, {SDL_SCANCODE_B, DIK_B}, {SDL_SCANCODE_N, DIK_N},
	{SDL_SCANCODE_M, DIK_M}, {SDL_SCANCODE_COMMA, DIK_COMMA}, {SDL_SCANCODE_PERIOD, DIK_PERIOD}, {SDL_SCANCODE_SLASH, DIK_SLASH},
	{SDL_SCANCODE_RSHIFT, DIK_RSHIFT}, {SDL_SCANCODE_KP_MULTIPLY, DIK_MULTIPLY}, {SDL_SCANCODE_LALT, DIK_LMENU}, {SDL_SCANCODE_SPACE, DIK_SPACE},
	{SDL_SCANCODE_CAPSLOCK, DIK_CAPITAL}, {SDL_SCANCODE_F1, DIK_F1}, {SDL_SCANCODE_F2, DIK_F2}, {SDL_SCANCODE_F3, DIK_F3}, {SDL_SCANCODE_F4, DIK_F4},
	{SDL_SCANCODE_F5, DIK_F5}, {SDL_SCANCODE_F6, DIK_F6}, {SDL_SCANCODE_F7, DIK_F7}, {SDL_SCANCODE_F8, DIK_F8}, {SDL_SCANCODE_F9, DIK_F9},
	{SDL_SCANCODE_F10, DIK_F10}, {SDL_SCANCODE_F11, DIK_F11}, {SDL_SCANCODE_F12, DIK_F12}, {SDL_SCANCODE_NUMLOCKCLEAR, DIK_NUMLOCK},
	{SDL_SCANCODE_SCROLLLOCK, DIK_SCROLL}, {SDL_SCANCODE_KP_7, DIK_NUMPAD7}, {SDL_SCANCODE_KP_8, DIK_NUMPAD8}, {SDL_SCANCODE_KP_9, DIK_NUMPAD9},
	{SDL_SCANCODE_KP_MINUS, DIK_SUBTRACT}, {SDL_SCANCODE_KP_4, DIK_NUMPAD4}, {SDL_SCANCODE_KP_5, DIK_NUMPAD5}, {SDL_SCANCODE_KP_6, DIK_NUMPAD6},
	{SDL_SCANCODE_KP_PLUS, DIK_ADD}, {SDL_SCANCODE_KP_1, DIK_NUMPAD1}, {SDL_SCANCODE_KP_2, DIK_NUMPAD2}, {SDL_SCANCODE_KP_3, DIK_NUMPAD3},
	{SDL_SCANCODE_KP_0, DIK_NUMPAD0}, {SDL_SCANCODE_KP_PERIOD, DIK_DECIMAL}, {SDL_SCANCODE_NONUSBACKSLASH, DIK_OEM_102},
	{SDL_SCANCODE_KP_ENTER, DIK_NUMPADENTER}, {SDL_SCANCODE_RCTRL, DIK_RCONTROL}, {SDL_SCANCODE_KP_DIVIDE, DIK_DIVIDE},
	{SDL_SCANCODE_PRINTSCREEN, DIK_SYSRQ}, {SDL_SCANCODE_RALT, DIK_RMENU}, {SDL_SCANCODE_PAUSE, DIK_PAUSE}, {SDL_SCANCODE_HOME, DIK_HOME},
	{SDL_SCANCODE_UP, DIK_UP}, {SDL_SCANCODE_PAGEUP, DIK_PRIOR}, {SDL_SCANCODE_LEFT, DIK_LEFT}, {SDL_SCANCODE_RIGHT, DIK_RIGHT}, {SDL_SCANCODE_END, DIK_END},
	{SDL_SCANCODE_DOWN, DIK_DOWN}, {SDL_SCANCODE_PAGEDOWN, DIK_NEXT}, {SDL_SCANCODE_INSERT, DIK_INSERT}, {SDL_SCANCODE_DELETE, DIK_DELETE},
	{SDL_SCANCODE_LGUI, DIK_LWIN}, {SDL_SCANCODE_RGUI, DIK_RWIN}, {SDL_SCANCODE_APPLICATION, DIK_APPS}
};

static SDL_Mutex *mouse_lock;
static DIDEVICEOBJECTDATA mouse_data[MOUSE_BUFFER];
static int mouse_count;

static HRESULT __stdcall succeed()
{
	return OK;
}

static HRESULT __stdcall fail()
{
	return FAILED;
}

/* Mouse events come in the main thread, the game asks for them in its own. */
static void add_mouse_data(int offset, int value)
{
	if (!value && offset <= DIMOFS_Z)
		return;
	SDL_LockMutex(mouse_lock);
	if (mouse_count < MOUSE_BUFFER)
	{
		mouse_data[mouse_count].dwOfs = offset;
		mouse_data[mouse_count++].dwData = value;
	}
	SDL_UnlockMutex(mouse_lock);
}

void linux_input_event(const SDL_Event *event)
{
	static float rest_x, rest_y;

	if (!mouse_lock)
		return;

	switch (event->type)
	{
		case SDL_EVENT_MOUSE_MOTION:
			rest_x += event->motion.xrel;
			rest_y += event->motion.yrel;
			add_mouse_data(DIMOFS_X, (int)rest_x);
			add_mouse_data(DIMOFS_Y, (int)rest_y);
			rest_x -= (int)rest_x;
			rest_y -= (int)rest_y;
			break;
		case SDL_EVENT_MOUSE_WHEEL:
			add_mouse_data(DIMOFS_Z, event->wheel.y > 0 ? 120 : event->wheel.y < 0 ? -120 : 0);
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
			if (event->button.button == SDL_BUTTON_LEFT || event->button.button == SDL_BUTTON_RIGHT)
				add_mouse_data(event->button.button == SDL_BUTTON_LEFT ? DIMOFS_BUTTON0 : DIMOFS_BUTTON1, event->button.down ? 0x80 : 0);
			break;
		case SDL_EVENT_WINDOW_FOCUS_GAINED:
			SDL_SetWindowRelativeMouseMode(linux_window, true);		/* hides the pointer and keeps it in the window, as DirectInput does */
			break;
	}
}

static HRESULT __stdcall mouse_get_data(IDirectInputDevice8 *self, DWORD size, DIDEVICEOBJECTDATA *data, DWORD *count, DWORD flags)
{
	SDL_LockMutex(mouse_lock);
	if (*count > mouse_count)
		*count = mouse_count;
	memcpy(data, mouse_data, *count * sizeof(*data));
	mouse_count -= *count;
	memmove(mouse_data, mouse_data + *count, mouse_count * sizeof(*data));
	SDL_UnlockMutex(mouse_lock);
	return OK;
}

static HRESULT __stdcall keyboard_get_state(IDirectInputDevice8 *self, DWORD size, void *state)
{
	const bool *down = SDL_GetKeyboardState(NULL);
	int i;

	memset(state, 0, size);

	for (i = 0; i < sizeof(keys) / sizeof(keys[0]); i++)
		if (down[keys[i].scancode])
			((unsigned char *)state)[keys[i].key] = 0x80;

	return OK;
}

/* the controllers: axes from 0 to 65535; one that SDL knows gets the axes and buttons an Xbox controller has in DirectInput */

static int hat_angle(int up, int right, int down, int left)
{
	static const signed char eighths[3][3] = {{7, 0, 1}, {6, -1, 2}, {5, 4, 3}};
	int eighth = eighths[1 + down - up][1 + right - left];

	return eighth < 0 ? -1 : eighth * 4500;
}

static HRESULT __stdcall joystick_get_state(IDirectInputDevice8 *self, DWORD size, void *result)
{
	DEVICE *device = (DEVICE *)self;
	DIJOYSTATE2 *state = result;
	int i;

	memset(state, 0, sizeof(*state));
	state->rgdwPOV[0] = state->rgdwPOV[1] = state->rgdwPOV[2] = state->rgdwPOV[3] = -1;
	if (!SDL_JoystickConnected(device->joystick))
		return DIERR_INPUTLOST;
	if (device->gamepad)
	{
		static const unsigned char buttons[] = {SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
			SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START,
			SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK};

		state->lX = SDL_GetGamepadAxis(device->gamepad, SDL_GAMEPAD_AXIS_LEFTX) + 32768;
		state->lY = SDL_GetGamepadAxis(device->gamepad, SDL_GAMEPAD_AXIS_LEFTY) + 32768;
		state->lZ = SDL_GetGamepadAxis(device->gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) - SDL_GetGamepadAxis(device->gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) + 32768;
		state->lRx = SDL_GetGamepadAxis(device->gamepad, SDL_GAMEPAD_AXIS_RIGHTX) + 32768;
		state->lRy = SDL_GetGamepadAxis(device->gamepad, SDL_GAMEPAD_AXIS_RIGHTY) + 32768;

		for (i = 0; i < sizeof(buttons); i++)
			state->rgbButtons[i] = SDL_GetGamepadButton(device->gamepad, buttons[i]) ? 0x80 : 0;

		state->rgdwPOV[0] = hat_angle(SDL_GetGamepadButton(device->gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP), SDL_GetGamepadButton(device->gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT),
			SDL_GetGamepadButton(device->gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN), SDL_GetGamepadButton(device->gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT));
		return OK;
	}

	for (i = 0; i < SDL_GetNumJoystickAxes(device->joystick) && i < 8; i++)
		(&state->lX)[i] = SDL_GetJoystickAxis(device->joystick, i) + 32768;

	for (i = 0; i < SDL_GetNumJoystickButtons(device->joystick) && i < 128; i++)
		state->rgbButtons[i] = SDL_GetJoystickButton(device->joystick, i) ? 0x80 : 0;

	for (i = 0; i < SDL_GetNumJoystickHats(device->joystick) && i < 4; i++)
	{
		int hat = SDL_GetJoystickHat(device->joystick, i);

		state->rgdwPOV[i] = hat_angle(hat & 1, hat >> 1 & 1, hat >> 2 & 1, hat >> 3 & 1);
	}

	return OK;
}

/* ponytail: no force feedback yet; SDL_Haptic has a constant force like DirectInput's */
static HRESULT __stdcall joystick_get_capabilities(IDirectInputDevice8 *self, void *result)
{
	DEVICE *device = (DEVICE *)self;
	DIDEVCAPS *caps = result;

	caps->dwFlags = 0;
	caps->dwAxes = device->gamepad ? 5 : SDL_GetNumJoystickAxes(device->joystick);
	caps->dwButtons = device->gamepad ? 10 : SDL_GetNumJoystickButtons(device->joystick);
	caps->dwPOVs = device->gamepad ? 1 : SDL_GetNumJoystickHats(device->joystick);
	return OK;
}

static ULONG __stdcall release(IDirectInputDevice8 *self)
{
	return 0;
}

#define COMMON .QueryInterface = fail, .AddRef = succeed, .Release = release, .SetProperty = succeed, .Acquire = succeed, .Unacquire = succeed, \
	.SetDataFormat = succeed, .SetEventNotification = succeed, .SetCooperativeLevel = succeed, .Poll = succeed, .EnumObjects = succeed, \
	.GetProperty = fail, .GetObjectInfo = fail, .GetDeviceInfo = fail, .RunControlPanel = fail, .CreateEffect = fail, .EnumEffects = succeed, \
	.SendForceFeedbackCommand = fail, .GetForceFeedbackState = fail

static const IDirectInputDevice8Vtbl keyboard_vtbl = {COMMON, .GetDeviceState = keyboard_get_state, .GetDeviceData = fail, .GetCapabilities = fail};
static const IDirectInputDevice8Vtbl mouse_vtbl = {COMMON, .GetDeviceState = fail, .GetDeviceData = mouse_get_data, .GetCapabilities = fail};
static const IDirectInputDevice8Vtbl joystick_vtbl = {COMMON, .GetDeviceState = joystick_get_state, .GetDeviceData = fail, .GetCapabilities = joystick_get_capabilities};
static DEVICE keyboard = {&keyboard_vtbl}, mouse = {&mouse_vtbl}, controllers[MAXIMUM_CONTROLLERS];

static HRESULT __stdcall create_device(IDirectInput8 *self, const void *guid, IDirectInputDevice8 **device, void *outer)
{
	int i;

	if (guid == GUID_SysKeyboard)
		*device = (IDirectInputDevice8 *)&keyboard;
	else if (guid == GUID_SysMouse)
	{
		mouse_lock = SDL_CreateMutex();
		*device = (IDirectInputDevice8 *)&mouse;
	}
	else
	{
		memcpy(&i, guid, sizeof(i));		/* enumerate_devices puts the number there */
		if (i < 0 || i >= MAXIMUM_CONTROLLERS || !controllers[i].joystick)
			return FAILED;
		*device = (IDirectInputDevice8 *)&controllers[i];
	}
	return OK;
}

static HRESULT __stdcall enumerate_devices(IDirectInput8 *self, DWORD type, void *callback, void *ref, DWORD flags)
{
	BOOL (__stdcall *found)(const DIDEVICEINSTANCE *instance, void *ref) = callback;
	int i, count = 0;
	SDL_JoystickID *list = SDL_GetJoysticks(&count);

	for (i = 0; i < count && i < MAXIMUM_CONTROLLERS; i++)
	{
		DEVICE *device = &controllers[i];
		DIDEVICEINSTANCE instance = {sizeof(instance)};
		const char *name;

		device->vtbl = &joystick_vtbl;
		device->gamepad = SDL_IsGamepad(list[i]) ? SDL_OpenGamepad(list[i]) : NULL;
		device->joystick = device->gamepad ? SDL_GetGamepadJoystick(device->gamepad) : SDL_OpenJoystick(list[i]);
		if (!device->joystick)
			continue;
		memcpy(&instance.guidInstance, &i, sizeof(i));
		((char *)&instance.guidInstance)[15] = 1;
		instance.guidProduct = *(GUID *)&(SDL_GUID){0};
		*(SDL_GUID *)&instance.guidProduct = SDL_GetJoystickGUID(device->joystick);
		name = SDL_GetJoystickName(device->joystick);
		snprintf(instance.tszInstanceName, sizeof(instance.tszInstanceName), "%s", name ? name : "Controller");
		strcpy(instance.tszProductName, instance.tszInstanceName);
		if (!found(&instance, ref))
			break;
	}

	SDL_free(list);
	return OK;
}

int linux_create_input(void *instance, unsigned int version, const void *iid, void **object, void *outer)
{
	static const IDirectInput8Vtbl vtbl = {fail, succeed, succeed, create_device, enumerate_devices};
	static IDirectInput8 input = {&vtbl};

	*object = &input;
	return OK;
}

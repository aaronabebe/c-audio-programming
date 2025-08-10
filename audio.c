#include <initguid.h>
#include <stdio.h>
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <math.h>
#include "base.h"

// https://learn.microsoft.com/en-us/windows/win32/api/mmdeviceapi/ne-mmdeviceapi-edataflow
#define eRender 0
// https://learn.microsoft.com/en-us/windows/win32/api/mmdeviceapi/ne-mmdeviceapi-erole
#define eConsole 0

static const GUID CLSID_MMDeviceEnumerator = {
    0xbcde0395, 0xe52f, 0x467c,
    {0x8e, 0x3d, 0xc4, 0x57, 0x92, 0x91, 0x69, 0x2e}
};

static const GUID IID_IMMDeviceEnumerator = {
    0xa95664d2, 0x9614, 0x4f35,
    {0xa7, 0x46, 0xde, 0x8d, 0xb6, 0x36, 0x17, 0xe6}
};

// Use IAudioClient2 instead of IAudioClient because we're on win10?
static const GUID IID_IAudioClient2 = {
    0x726778cd, 0xf60a, 0x4eda,
    {0x82, 0xde, 0xe4, 0x76, 0x10, 0xcd, 0x78, 0xaa}
};

static const GUID IID_IAudioRenderClient = {
    0xf294acfc, 0x3146, 0x4483,
    {0xa7, 0xbf, 0xad, 0xdc, 0xa7, 0xc2, 0x60, 0xe2}
};

int main() {
	HRESULT hr;
	IMMDeviceEnumerator* deviceEnumerator = NULL;
	IMMDevice* audioDevice = NULL;
	IAudioClient* audioClient = NULL;
	IAudioRenderClient* renderClient = NULL;
	WAVEFORMATEX* waveFormat = NULL;
	u32 bufferFrameCount;
	u32 numFramesPadding;
	u32 numFramesAvailable;

	hr = CoInitialize(NULL);

	hr = CoCreateInstance(&CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL, 
			&IID_IMMDeviceEnumerator, (void**)&deviceEnumerator);


	// lpVtbl is a pointer to the "virtual function table" (vtable) - it's how COM objects implement polymorphism and interface calls in C.
	hr = deviceEnumerator->lpVtbl->GetDefaultAudioEndpoint(deviceEnumerator, eRender, eConsole, &audioDevice);
	hr = audioDevice->lpVtbl->Activate(audioDevice, &IID_IAudioClient2, CLSCTX_ALL, NULL, (void**)&audioClient);
	hr = audioClient->lpVtbl->GetMixFormat(audioClient, &waveFormat);

	printf("nChannels: %d, nSamplesPerSec: %d\n", waveFormat->nChannels, waveFormat->nSamplesPerSec);

	hr = audioClient->lpVtbl->Initialize(audioClient, AUDCLNT_SHAREMODE_SHARED, 
			0, 10000000, 0, waveFormat, NULL);

	hr = audioClient->lpVtbl->GetBufferSize(audioClient, &bufferFrameCount);
	printf("bufferFrameCount: %d\n", bufferFrameCount);

	hr = audioClient->lpVtbl->GetService(audioClient, &IID_IAudioRenderClient, (void**)&renderClient);

	hr = audioClient->lpVtbl->Start(audioClient);

	f32 freq = 440.0f;
	f32 phase = 0.0f;

	for (int i = 0; i < 1000; i++) {
		hr = audioClient->lpVtbl->GetCurrentPadding(audioClient, &numFramesPadding);
		numFramesAvailable = bufferFrameCount - numFramesPadding;

		if (numFramesAvailable > 0) {
			BYTE* pData;
			hr = renderClient->lpVtbl->GetBuffer(renderClient, numFramesAvailable, &pData);

			f32* floatBuffer = (f32*)pData;

			for (u32 frame = 0; frame < numFramesAvailable; frame++){
				f32 sample = sinf(phase) * 0.3f;

				floatBuffer[frame * 2] = sample;
				floatBuffer[frame * 2 + 1] = sample;

				phase += 2.0f * 3.14159f * freq / waveFormat->nSamplesPerSec;
				if (phase > 2.0f * 3.14159f) phase -= 2.0f * 3.14159f;

			}

			hr = renderClient->lpVtbl->ReleaseBuffer(renderClient, numFramesAvailable, 0);
		}

		Sleep(10);

	}

	hr = audioClient->lpVtbl->Stop(audioClient);

	CoTaskMemFree(waveFormat);
	if (renderClient) renderClient->lpVtbl->Release(renderClient);
	if (audioClient) audioClient->lpVtbl->Release(audioClient);
	if (audioDevice) audioDevice->lpVtbl->Release(audioDevice);
	if (deviceEnumerator) deviceEnumerator->lpVtbl->Release(deviceEnumerator);
	CoUninitialize();

	return 0;
}

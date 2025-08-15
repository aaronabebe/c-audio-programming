#include <initguid.h>
#include <stdbool.h>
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

struct wav_header {
	u16 audio_format;
	u16 n_channels;
	u32 sample_rate;
	u32 byte_rate;
	u16 block_align;
	u16 bits_per_sample;
	u32 data_size;
};

int main() {

	// file loading code
	FILE *fp;

	fp = fopen("C:\\Users\\Aaron\\Downloads\\AGENTS\ OF\ LOVE_MIX6_NOLIM_APR25.wav", "rb");
	// fp = fopen("C:\\Users\\Aaron\\Desktop\\AARON_ERIKA_SAMPLES\\BAUERNFEST\\FULL.wav", "rb");

	char riff[4], wave[4];
	u32 file_size;

	fread(riff, 4, 1, fp);
	fread(&file_size, 4, 1, fp);
	fread(wave, 4, 1, fp);

	struct wav_header wh = {0};
	bool found_fmt = false, found_data = false;

	while (!found_fmt || !found_data){
		char chunk_id[5] = {0};
		u32 chunk_size;

		fread(chunk_id, 4, 1, fp);
		fread(&chunk_size, 4, 1, fp);

		printf("Found chunk: %s, with size: %d\n", chunk_id, chunk_size);

		if (strncmp(chunk_id, "fmt ", 4) == 0) {
			fread(&wh.audio_format, 2, 1, fp);
			fread(&wh.n_channels, 2, 1, fp);
			fread(&wh.sample_rate, 4, 1, fp);
			fread(&wh.byte_rate, 4, 1, fp);
			fread(&wh.block_align, 2, 1, fp);
			fread(&wh.bits_per_sample, 2, 1, fp);

			if (chunk_size > 16) {
				fseek(fp, chunk_size - 16, SEEK_CUR);
			}

			found_fmt = true;

		} else if (strncmp(chunk_id, "data", 4) == 0) {
			wh.data_size = chunk_size;
			found_data = true;
		} else {
			printf("Skipping chunk %s\n", chunk_id);
			fseek(fp, chunk_size, SEEK_CUR);
		}
	}


	printf("audio_format: %d, n_channels: %d, sample_rate: %d\n", wh.audio_format, wh.n_channels, wh.sample_rate);


	void* samples;
	u32 num_samples;

	if (wh.bits_per_sample == 16) {
		samples = malloc(wh.data_size);
		num_samples = wh.data_size / sizeof(u16);
	} else if (wh.bits_per_sample == 32) {
		samples = malloc(wh.data_size);
		num_samples = wh.data_size / sizeof(u32);
	} else {
		printf("problems %d", wh.bits_per_sample);
	}


	fread(samples, 1, wh.data_size, fp);


	// audio playback code
	HRESULT hr;
	IMMDeviceEnumerator* deviceEnumerator = NULL;
	IMMDevice* audioDevice = NULL;
	IAudioClient* audioClient = NULL;
	IAudioRenderClient* renderClient = NULL;
	u32 bufferFrameCount;
	u32 numFramesPadding;
	u32 numFramesAvailable;

	hr = CoInitialize(NULL);

	hr = CoCreateInstance(&CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL, 
			&IID_IMMDeviceEnumerator, (void**)&deviceEnumerator);


	// lpVtbl is a pointer to the "virtual function table" (vtable) - it's how COM objects implement polymorphism and interface calls in C.
	hr = deviceEnumerator->lpVtbl->GetDefaultAudioEndpoint(deviceEnumerator, eRender, eConsole, &audioDevice);
	hr = audioDevice->lpVtbl->Activate(audioDevice, &IID_IAudioClient2, CLSCTX_ALL, NULL, (void**)&audioClient);

	// this loads waveformat from windows client
	// WAVEFORMATEX* systemFormat = NULL;
	// hr = audioClient->lpVtbl->GetMixFormat(audioClient, &systemFormat);
	// printf("System format: %d channels, %d Hz, %d bits\n", 
	//        systemFormat->nChannels, systemFormat->nSamplesPerSec, systemFormat->wBitsPerSample);
	
	// this creates custom wave format based on the loaded wave file
	WAVEFORMATEX wavFormat = {0};
	wavFormat.wFormatTag = WAVE_FORMAT_PCM;
	wavFormat.nChannels = wh.n_channels;      
	wavFormat.nSamplesPerSec = wh.sample_rate;
	wavFormat.wBitsPerSample = wh.bits_per_sample;
	wavFormat.nBlockAlign = (wavFormat.nChannels * wavFormat.wBitsPerSample) / 8;
	wavFormat.nAvgBytesPerSec = wavFormat.nSamplesPerSec * wavFormat.nBlockAlign;
	
	DWORD initStreamFlags = ( AUDCLNT_STREAMFLAGS_RATEADJUST 
                        | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
                        | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY );

	hr = audioClient->lpVtbl->Initialize(audioClient, AUDCLNT_SHAREMODE_SHARED, 
			initStreamFlags, 10000000, 0, &wavFormat, NULL);

	if (FAILED(hr)) {
	    printf("Initialize failed with HRESULT: 0x%lx\n", hr);
	    if (hr == AUDCLNT_E_UNSUPPORTED_FORMAT) {
		printf("Format not supported!\n");
	    }
	    return -1;
	}

	hr = audioClient->lpVtbl->GetBufferSize(audioClient, &bufferFrameCount);
	hr = audioClient->lpVtbl->GetService(audioClient, &IID_IAudioRenderClient, (void**)&renderClient);

	hr = audioClient->lpVtbl->Start(audioClient);

	u32 samples_played = 0;

	while(samples_played < num_samples) {
		hr = audioClient->lpVtbl->GetCurrentPadding(audioClient, &numFramesPadding);
		numFramesAvailable = bufferFrameCount - numFramesPadding;

		if (numFramesAvailable > 0) {
			BYTE* pData;
			hr = renderClient->lpVtbl->GetBuffer(renderClient, numFramesAvailable, &pData);

			if (wh.bits_per_sample == 16) {
				u16* samples_16 = (u16*)samples;
				u16* floatBuffer = (u16*)pData;
				printf("16bit");
				for (u32 frame = 0; frame < numFramesAvailable && samples_played < num_samples; frame++){
					for (int channel = 0; channel < wavFormat.nChannels; channel++) {
						floatBuffer[frame * wavFormat.nChannels + channel] = samples_16[samples_played++];
					}

				}
			} else if (wh.bits_per_sample == 32) {
				u32* floatBuffer = (u32*)pData;
				u32* samples_32 = (u32*)samples;
				printf("32bit");
				for (u32 frame = 0; frame < numFramesAvailable && samples_played < num_samples; frame++){
					for (int channel = 0; channel < wavFormat.nChannels; channel++) {
						floatBuffer[frame * wavFormat.nChannels + channel] = samples_32[samples_played++];
					}

				}
			} else {
				printf("problems %d", wh.bits_per_sample);
			}

			hr = renderClient->lpVtbl->ReleaseBuffer(renderClient, numFramesAvailable, 0);
		}

		Sleep(10);

	}


	hr = audioClient->lpVtbl->Stop(audioClient);

	// CoTaskMemFree(wavFormat);
	if (renderClient) renderClient->lpVtbl->Release(renderClient);
	if (audioClient) audioClient->lpVtbl->Release(audioClient);
	if (audioDevice) audioDevice->lpVtbl->Release(audioDevice);
	if (deviceEnumerator) deviceEnumerator->lpVtbl->Release(deviceEnumerator);
	CoUninitialize();

	return 0;
}

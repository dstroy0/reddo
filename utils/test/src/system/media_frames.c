// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// media_frames.c: the frames of a video file as Windows reads them, through the source reader of Media Foundation. The
// harness builds it and compares its frames with those of a writer of reddo (harness_mpeg4.py).
//
// media_frames <video> <out>: each frame goes to <out> as NV12, with its rows as Windows gives them. A line for the
// whole file has the sides, the bytes of a row and the rows of the luma. The count of the frames and the last time
// follow, in parts of 100 nanoseconds.
//
// media_frames <video> <out> sound: the AC-3 of the file goes to <out> as the converter of Windows packs it for a
// receiver (IEC 61937). The converter reads the head of each frame itself. The line has the samples in a second, the
// channels and the bytes (harness_ac3.py)
#define COBJMACROS
#define INITGUID
#include <windows.h>

#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

// the words of a line at most
#define LINE_BYTES 160

// `value` in decimal digits put at `at`. The answer is the place after them
static int decimal_put(char *line, int at, unsigned long long value)
{
    char digits[24];
    int count = 0;
    do
    {
        // a digit is 0 to 9
        digits[count] = (char)('0' + (int)(value % 10ULL));
        value /= 10ULL;
        count += 1;
    } while (value != 0ULL);
    while (count > 0)
    {
        count -= 1;
        line[at] = digits[count];
        at += 1;
    }
    line[at] = ' ';
    return at + 1;
}

static void line_written(const char *line, int count)
{
    DWORD written = 0;
    (void)WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), line, (DWORD)count, &written, NULL);
}

// the place and the code of a call that failed, as the answer of the program
static int failed(const char *where, HRESULT code)
{
    char line[LINE_BYTES];
    int at = 0;
    for (; where[at] != '\0'; at += 1)
    {
        line[at] = where[at];
    }
    line[at] = ' ';
    // the code reads as its 32 bits
    at = decimal_put(line, at + 1, (unsigned long)code);
    line[at] = '\n';
    line_written(line, at + 1);
    return 1;
}

// the reader of the file `path` set to give frames of NV12
static HRESULT reader_opened(const wchar_t *path, IMFSourceReader **reader)
{
    HRESULT code = MFCreateSourceReaderFromURL(path, NULL, reader);
    IMFMediaType *type = NULL;
    code = SUCCEEDED(code) ? MFCreateMediaType(&type) : code;
    code = SUCCEEDED(code) ? IMFMediaType_SetGUID(type, &MF_MT_MAJOR_TYPE, &MFMediaType_Video) : code;
    code = SUCCEEDED(code) ? IMFMediaType_SetGUID(type, &MF_MT_SUBTYPE, &MFVideoFormat_NV12) : code;
    code = SUCCEEDED(code)
               ? IMFSourceReader_SetCurrentMediaType(*reader, (DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, NULL, type)
               : code;
    if (type != NULL)
    {
        IMFMediaType_Release(type);
    }
    return code;
}

// the sound of the file `path` put into the file `to`, and the answer of the program
static int sound_read(const wchar_t *path, const wchar_t *to)
{
    const DWORD stream = (DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    IMFSourceReader *reader = NULL;
    IMFMediaType *type = NULL;
    HRESULT code = MFCreateSourceReaderFromURL(path, NULL, &reader);
    code = SUCCEEDED(code) ? MFCreateMediaType(&type) : code;
    code = SUCCEEDED(code) ? IMFMediaType_SetGUID(type, &MF_MT_MAJOR_TYPE, &MFMediaType_Audio) : code;
    code = SUCCEEDED(code) ? IMFMediaType_SetGUID(type, &MF_MT_SUBTYPE, &MFAudioFormat_Dolby_AC3_SPDIF) : code;
    code = SUCCEEDED(code) ? IMFSourceReader_SetCurrentMediaType(reader, stream, NULL, type) : code;
    if (FAILED(code))
    {
        return failed("the reader refuses the sound", code);
    }
    IMFMediaType_Release(type);
    UINT32 rate = 0;
    UINT32 channels = 0;
    (void)IMFSourceReader_GetCurrentMediaType(reader, stream, &type);
    (void)IMFMediaType_GetUINT32(type, &MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate);
    (void)IMFMediaType_GetUINT32(type, &MF_MT_AUDIO_NUM_CHANNELS, &channels);
    IMFMediaType_Release(type);
    const HANDLE out = CreateFileW(to, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    unsigned long long whole = 0ULL;
    for (;;)
    {
        DWORD flags = 0;
        IMFSample *sample = NULL;
        code = IMFSourceReader_ReadSample(reader, stream, 0, NULL, &flags, NULL, &sample);
        if (SUCCEEDED(code) && (sample != NULL))
        {
            IMFMediaBuffer *buffer = NULL;
            BYTE *bytes = NULL;
            DWORD held = 0;
            DWORD written = 0;
            code = IMFSample_ConvertToContiguousBuffer(sample, &buffer);
            code = SUCCEEDED(code) ? IMFMediaBuffer_Lock(buffer, &bytes, NULL, &held) : code;
            if (SUCCEEDED(code))
            {
                (void)WriteFile(out, bytes, held, &written, NULL);
                (void)IMFMediaBuffer_Unlock(buffer);
                whole += held;
            }
            if (buffer != NULL)
            {
                IMFMediaBuffer_Release(buffer);
            }
            IMFSample_Release(sample);
        }
        if (FAILED(code) || ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0))
        {
            break;
        }
    }
    (void)CloseHandle(out);
    IMFSourceReader_Release(reader);
    if (FAILED(code))
    {
        return failed("the sound refuses", code);
    }
    char line[LINE_BYTES];
    int at = decimal_put(line, 0, rate);
    at = decimal_put(line, at, channels);
    at = decimal_put(line, at, whole);
    line[at] = '\n';
    line_written(line, at + 1);
    return 0;
}

int wmain(int count, wchar_t **words)
{
    if ((count != 3) && (count != 4))
    {
        return failed("media_frames <video> <out> [sound]", 0);
    }
    HRESULT code = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    code = SUCCEEDED(code) ? MFStartup(MF_VERSION, MFSTARTUP_LITE) : code;
    if (SUCCEEDED(code) && (count == 4))
    {
        return sound_read(words[1], words[2]);
    }
    IMFSourceReader *reader = NULL;
    code = SUCCEEDED(code) ? reader_opened(words[1], &reader) : code;
    if (FAILED(code))
    {
        return failed("the reader refuses", code);
    }
    const HANDLE out = CreateFileW(words[2], GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    unsigned long long frames = 0ULL;
    unsigned long long last = 0ULL;
    unsigned long long size = 0ULL;
    unsigned int row = 0u;
    unsigned int high = 0u;
    for (;;)
    {
        DWORD flags = 0;
        LONGLONG time = 0;
        IMFSample *sample = NULL;
        code = IMFSourceReader_ReadSample(reader, (DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, NULL, &flags, &time,
                                          &sample);
        if (FAILED(code) || ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0))
        {
            break;
        }
        if (sample == NULL)
        {
            continue;
        }
        IMFMediaBuffer *buffer = NULL;
        BYTE *bytes = NULL;
        DWORD held = 0;
        code = IMFSample_ConvertToContiguousBuffer(sample, &buffer);
        code = SUCCEEDED(code) ? IMFMediaBuffer_Lock(buffer, &bytes, NULL, &held) : code;
        if (SUCCEEDED(code))
        {
            IMFMediaType *type = NULL;
            UINT32 stride = 0;
            (void)IMFSourceReader_GetCurrentMediaType(reader, (DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, &type);
            (void)IMFMediaType_GetUINT64(type, &MF_MT_FRAME_SIZE, &size);
            (void)IMFMediaType_GetUINT32(type, &MF_MT_DEFAULT_STRIDE, &stride);
            IMFMediaType_Release(type);
            row = (stride != 0) ? stride : (unsigned int)(size >> 32u);
            // NV12 has one and a half rows for each row of luma
            high = (held / row) * 2u / 3u;
            DWORD written = 0;
            (void)WriteFile(out, bytes, held, &written, NULL);
            (void)IMFMediaBuffer_Unlock(buffer);
            frames += 1ULL;
            // a time is not negative
            last = (unsigned long long)time;
        }
        if (buffer != NULL)
        {
            IMFMediaBuffer_Release(buffer);
        }
        IMFSample_Release(sample);
    }
    (void)CloseHandle(out);
    IMFSourceReader_Release(reader);
    (void)MFShutdown();
    if (FAILED(code))
    {
        return failed("a frame refuses", code);
    }
    char line[LINE_BYTES];
    int at = decimal_put(line, 0, size >> 32u);
    at = decimal_put(line, at, size & 0xffffffffULL);
    at = decimal_put(line, at, row);
    at = decimal_put(line, at, high);
    at = decimal_put(line, at, frames);
    at = decimal_put(line, at, last);
    line[at] = '\n';
    line_written(line, at + 1);
    return 0;
}

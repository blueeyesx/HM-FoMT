// HMFoMT: emulator GBA (inti mGBA) untuk S60 3rd FP1/FP2
#include <aknapp.h>
#include <akndoc.h>
#include <aknappui.h>
#include <aknquerydialog.h>
#include <aknnotewrappers.h>
#include <eikstart.h>
#include <coecntrl.h>
#include <fbs.h>
#include <bautils.h>
#include <f32file.h>
#include <eikmenub.h>
#include <eikenv.h>
#include <mdaaudiooutputstream.h>
#include <mda/common/audio.h>
#include <GLES/egl.h>
#include <GLES/gl.h>
#include <w32std.h>
#include <HMFoMT.rsg>
#include <avkon.hrh>
#include "HMFoMT.hrh"
#include "bridge.h"

const TUid KUidHm = { 0xE84F4D54 };
_LIT(KDirE, "E:\\Data\\HMFoMT\\");
_LIT(KDirC, "C:\\Data\\HMFoMT\\");
const TInt KSavSize = 0x8000;

struct THmConfig { TInt iOri; TInt iView; TInt iSkip; TInt iDynarec; TInt iGles; };
struct THmConfigV1 { TInt iOri; TInt iView; TInt iSkip; };
// iMap[0] == 0 berarti memakai tombol bawaan
struct THmExtra { TInt iVol; TInt iMap[10]; };
const TInt KBufs = 8;
const TInt KMaxPending = 3;    // batasi antrean suara agar latensi tetap rendah
const TInt KAudioChunkBytes = 1600; // sekitar 50 ms pada 16 kHz mono 16-bit

class CEglRenderer : public CBase
    {
public:
    static CEglRenderer* NewL(RWindow& aWindow, const TSize& aSize)
        {
        CEglRenderer* self = new (ELeave) CEglRenderer;
        CleanupStack::PushL(self);
        self->ConstructL(aWindow, aSize);
        CleanupStack::Pop(self);
        return self;
        }
    ~CEglRenderer()
        {
        if (iDisplay != EGL_NO_DISPLAY)
            {
            if (iContext != EGL_NO_CONTEXT && iSurface != EGL_NO_SURFACE)
                {
                eglMakeCurrent(iDisplay, iSurface, iSurface, iContext);
                if (iTexture) glDeleteTextures(1, &iTexture);
                }
            eglMakeCurrent(iDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
            if (iSurface != EGL_NO_SURFACE) eglDestroySurface(iDisplay, iSurface);
            if (iContext != EGL_NO_CONTEXT) eglDestroyContext(iDisplay, iContext);
            eglTerminate(iDisplay);
            }
        }
    TBool IsPowerVRHardware() const
        {
        // N95 8GB uses the PowerVR MBX hardware OpenGL ES driver.
        // Reject software/unknown renderers instead of silently claiming GPU use.
        const GLubyte* renderer = glGetString(GL_RENDERER);
        if (!renderer) return EFalse;
        TPtrC8 name((const TUint8*)renderer);
        return (name.FindF(_L8("PowerVR")) != KErrNotFound ||
                name.FindF(_L8("MBX")) != KErrNotFound);
        }
    void Resize(const TSize& aSize)
        {
        if (iDisplay == EGL_NO_DISPLAY || iSurface == EGL_NO_SURFACE) return;
        eglMakeCurrent(iDisplay, iSurface, iSurface, iContext);
        glViewport(0, 0, aSize.iWidth, aSize.iHeight);
        }
    void Draw(const TUint16* aPixels, const TSize& aSize, TInt aMode, TBool aPortrait)
        {
        if (!aPixels || iDisplay == EGL_NO_DISPLAY) return;
        if (!eglMakeCurrent(iDisplay, iSurface, iSurface, iContext)) return;
        glViewport(0, 0, aSize.iWidth, aSize.iHeight);
        glClear(GL_COLOR_BUFFER_BIT);
        if (aMode != 2)
            {
            const TInt ratioW = aPortrait ? ((aMode == 1) ? 3 : 2) : ((aMode == 1) ? 4 : 3);
            const TInt ratioH = aPortrait ? ((aMode == 1) ? 4 : 3) : 3;
            TInt w = aSize.iWidth, h = aSize.iHeight;
            if (aSize.iWidth * ratioH <= aSize.iHeight * ratioW)
                h = w * ratioH / ratioW;
            else
                w = h * ratioW / ratioH;
            glViewport((aSize.iWidth - w) / 2, (aSize.iHeight - h) / 2, w, h);
            }
        glBindTexture(GL_TEXTURE_2D, iTexture);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 160, GL_RGB,
            GL_UNSIGNED_SHORT_5_6_5, aPixels);
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glVertexPointer(2, GL_SHORT, 0, KVertices);
        glTexCoordPointer(2, GL_FIXED, 0, aPortrait ? KTexCoordsPortrait : KTexCoords);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        eglSwapBuffers(iDisplay, iSurface);
        }
private:
    CEglRenderer() : iDisplay(EGL_NO_DISPLAY), iConfig(0),
        iContext(EGL_NO_CONTEXT), iSurface(EGL_NO_SURFACE), iTexture(0) {}
    void ConstructL(RWindow& aWindow, const TSize& aSize)
        {
        EGLint attrs[] = {
            EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
            EGL_BUFFER_SIZE, 16,
            EGL_DEPTH_SIZE, 0,
            EGL_NONE
            };
        EGLint count = 0;
        iDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (iDisplay == EGL_NO_DISPLAY) User::Leave(KErrNotSupported);
        if (!eglInitialize(iDisplay, 0, 0)) User::Leave(KErrNotSupported);
        if (!eglChooseConfig(iDisplay, attrs, &iConfig, 1, &count) || count < 1)
            User::Leave(KErrNotSupported);
        iContext = eglCreateContext(iDisplay, iConfig, EGL_NO_CONTEXT, 0);
        if (iContext == EGL_NO_CONTEXT) User::Leave(KErrNotSupported);
        iSurface = eglCreateWindowSurface(iDisplay, iConfig, &aWindow, 0);
        if (iSurface == EGL_NO_SURFACE) User::Leave(KErrNotSupported);
        if (!eglMakeCurrent(iDisplay, iSurface, iSurface, iContext))
            User::Leave(KErrNotSupported);
        glGenTextures(1, &iTexture);
        glBindTexture(GL_TEXTURE_2D, iTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 256, 256, 0,
            GL_RGB, GL_UNSIGNED_SHORT_5_6_5, 0);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_TEXTURE_2D);
        glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        glViewport(0, 0, aSize.iWidth, aSize.iHeight);
        }
    static const GLshort KVertices[8];
    static const GLfixed KTexCoords[8];
    static const GLfixed KTexCoordsPortrait[8];
    EGLDisplay iDisplay;
    EGLConfig iConfig;
    EGLContext iContext;
    EGLSurface iSurface;
    GLuint iTexture;
    };
const GLshort CEglRenderer::KVertices[8] =
    { -1, -1, 1, -1, -1, 1, 1, 1 };
const GLfixed CEglRenderer::KTexCoords[8] =
    { 0, 40960, 65536, 40960, 0, 0, 65536, 0 };
const GLfixed CEglRenderer::KTexCoordsPortrait[8] =
    { 0, 0, 0, 40960, 65536, 0, 65536, 40960 };

class CHmView : public CCoeControl, public MMdaAudioOutputStreamCallback
    {
public:
    void ConstructL(const TRect& aRect)
        {
        CreateWindowL();
        iCfg.iOri = 0; iCfg.iView = 0; iCfg.iSkip = 1;
        iBmp = NULL; iRom = NULL; iStream = NULL; iGlesRenderer = NULL;
        iRunning = EFalse; iReady = EFalse; iPending = 0; iNextBuf = 0;
        iWrites = iPlayed = iLastErr = iPeak = 0; iSavCrc = 0; iKeys = 0; iCount = 0;
        Mem::FillZ(&iExtra, sizeof(iExtra));
        iCfg.iDynarec = 0; iCfg.iGles = 0; // aman: Interpreter + renderer software
        iExtra.iVol = 2;
        iOpenErr = iPropErr = 999;   // 999 = belum dijawab sistem
        iMapStep = -1;
        User::LeaveIfError(iFs.Connect());
        // Prioritas Idle dapat membuat loop game/audio kelaparan.
        iFrameTimer = CPeriodic::NewL(CActive::EPriorityLow);
        SetRect(aRect);
        ActivateL();
        }

    ~CHmView()
        {
        delete iFrameTimer;
        delete iGlesRenderer;
        if (iStream) { iStream->Stop(); delete iStream; }
        if (iRunning) { TRAP_IGNORE(FlushSaveL()); br_close(); }
        delete iRom;
        delete iBmp;
        iFs.Close();
        }

    // Cari ROM .gba pertama di folder data
    void LoadRomL()
        {
        CDir* list = NULL;
        const TDesC* dirs[] = { &KDirE(), &KDirC() };
        TFileName path;
        for (TInt i = 0; i < 2 && !path.Length(); ++i)
            {
            TFileName spec(*dirs[i]); spec.Append(_L("*.gba"));
            if (iFs.GetDir(spec, KEntryAttNormal, ESortByName, list) == KErrNone && list->Count())
                {
                iDir = *dirs[i];
                path = iDir; path.Append((*list)[0].iName);
                }
            delete list; list = NULL;
            }
        if (!path.Length())
            {
            Note(_L("Taruh file .gba di E:\\Data\\HMFoMT\\ lalu buka lagi"));
            return;
            }
        iRom = ReadL(path);
        if (!iRom) User::Leave(KErrCorrupt);

        TFileName name = Path(_L("game.sav"));
        HBufC8* sav = ReadL(name);
        if (!sav)
            {
            sav = HBufC8::NewMaxL(KSavSize);
            sav->Des().Fill(TChar(0xFF));
            }
        CleanupStack::PushL(sav);
        LoadConfigL();
        if (!br_open(iRom->Ptr(), iRom->Length(), sav->Ptr(), sav->Length()))
            User::Leave(KErrNotSupported);
        CleanupStack::PopAndDestroy(sav);
        iRunning = ETrue;
        if (iCfg.iGles)
            {
            TRAPD(glErr, iGlesRenderer = CEglRenderer::NewL(Window(), Size()));
            if (glErr != KErrNone || !iGlesRenderer || !iGlesRenderer->IsPowerVRHardware()) { delete iGlesRenderer; iGlesRenderer = NULL; iCfg.iGles = 0; SaveConfigL(); }
            }
        br_frameskip(iCfg.iSkip);
        LoadCheatsL();
        LoadExtraL();
        iStream = CMdaAudioOutputStream::NewL(*this);
        iStream->Open(&iSettings);
        
        iFrameTimer->Start(0, 16667, TCallBack(Tick, this));
        }

    void SetPaused(TBool aPause)
        {
        if (!iRunning) return;
        iFrameTimer->Cancel();
        iKeys = 0;
        if (aPause)
            {
            if (iStream) iStream->Stop();
            ResetAudio();
            TRAP_IGNORE(FlushSaveL());
            }
        else
            {
            
            iFrameTimer->Start(0, 16667, TCallBack(Tick, this));
            }
        }

    void CommandL(TInt aCmd)
        {
        if (!iRunning) return;
        if (aCmd >= EHmSave1 && aCmd <= EHmSave3) SaveStateL(aCmd - EHmSave1 + 1);
        else if (aCmd >= EHmLoad1 && aCmd <= EHmLoad3) LoadStateL(aCmd - EHmLoad1 + 1);
        else if (aCmd == EHmCheatAdd) AddCheatL();
        else if (aCmd == EHmCheatReload) { br_cheat_clear(); LoadCheatsL(); }
        else if (aCmd == EHmCheatOn) br_cheat_enable(1);
        else if (aCmd == EHmCheatOff) br_cheat_enable(0);
        else if (aCmd == EHmCheatClear) br_cheat_clear();
        else if (aCmd >= EHmView32 && aCmd <= EHmViewFull) { iCfg.iView = aCmd - EHmView32; SaveConfigL(); Clear(); }
        else if (aCmd >= EHmSkip0 && aCmd <= EHmSkip4) { iCfg.iSkip = aCmd - EHmSkip0; br_frameskip(iCfg.iSkip); SaveConfigL(); }
        else if (aCmd >= EHmVol0 && aCmd <= EHmVol3) { iExtra.iVol = aCmd - EHmVol0; ApplyVolume(); SaveExtraL(); }
        else if (aCmd == EHmVolInfo) AudioInfo();
        else if (aCmd == EHmCpuInterpreter)
            {
            iCfg.iDynarec = 0; SaveConfigL();
            Note(_L("Interpreter"));
            }
        else if (aCmd == EHmDynarecOn)
            {
            // Belum ada backend ARM Dynarec terintegrasi untuk Symbian.
            iCfg.iDynarec = 0; SaveConfigL();
            Note(_L("ARM Dynarec belum tersedia. Interpreter tetap aktif."));
            }
        else if (aCmd == EHmGlesOn)
            {
            if (iGlesRenderer)
                {
                delete iGlesRenderer; iGlesRenderer = NULL;
                iCfg.iGles = 0; SaveConfigL();
                Note(_L("OpenGL ES 1.1 OFF - software renderer"));
                }
            else
                {
                TRAPD(glErr, iGlesRenderer = CEglRenderer::NewL(Window(), Size()));
                if (glErr == KErrNone && iGlesRenderer &&
                    iGlesRenderer->IsPowerVRHardware())
                    {
                    iCfg.iGles = 1; SaveConfigL();
                    Note(_L("GPU PowerVR MBX aktif - OpenGL ES 1.1"));
                    }
                else
                    {
                    delete iGlesRenderer; iGlesRenderer = NULL;
                    iCfg.iGles = 0; SaveConfigL();
                    Note(_L("GPU PowerVR MBX tidak terdeteksi - GLES dimatikan"));
                    }
                }
            }
        else if (aCmd == EHmMapSet) { iKeys = 0; iMapStep = 0; DrawNow(); }
        else if (aCmd == EHmMapReset) { iKeys = 0; iMapStep = -1; Mem::FillZ(iExtra.iMap, sizeof(iExtra.iMap)); SaveExtraL(); DrawNow(); }
        }

    TInt Orientation() const { return iCfg.iOri; }
    void SetOrientationL(TInt aOri) { iCfg.iOri = aOri; if (iRunning) { SaveConfigL(); Render(); DrawNow(); } }

    void MaoscOpenComplete(TInt aError)
        {
        iOpenErr = aError;
        if (aError != KErrNone) return;
        TRAPD(err, iStream->SetAudioPropertiesL(TMdaAudioDataSettings::ESampleRate16000Hz, TMdaAudioDataSettings::EChannelsMono));
        iPropErr = err;
        if (err != KErrNone) return;
        iStream->SetPriority(EMdaPriorityNormal, EMdaPriorityPreferenceNone);
        iReady = ETrue;
        ApplyVolume();
        }
    void MaoscBufferCopied(TInt aError, const TDesC8& aBuf)
        {
        if (iPending > 0) --iPending;
        if (aError == KErrNone) ++iPlayed; else iLastErr = aError;
        for (TInt i = 0; i < KBufs; ++i) if (iAudio[i].Ptr() == aBuf.Ptr()) iAudio[i].Zero();
        }
    void MaoscPlayComplete(TInt aError)
        {
        iLastErr = aError;
        iPending = 0;
        
        }

private:
    void ApplyVolume()
        {
        if (iReady) iStream->SetVolume(iStream->MaxVolume() * iExtra.iVol / 3);
        }

    // Buffer sekitar 50 ms. Callback audio MDA harus tetap mendapat waktu
    // dari active scheduler; antrean penuh tidak boleh menyebabkan sampel dibuang.
    void PlayAudio()
        {
        if (!iReady || !iStream || iPending >= KMaxPending) return;
        TBuf8<8192>& b = iAudio[iNextBuf];
        TInt len = b.Length();
        if (len >= b.MaxLength()) { b.Zero(); len = 0; }
        TInt16* out = reinterpret_cast<TInt16*>(const_cast<TUint8*>(b.Ptr()) + len);
        TInt n = br_audio(out, Min((b.MaxLength() - len) / 2, 800));
        for (TInt i = 0; i < n; ++i) iPeak = Max(iPeak, Abs(TInt(out[i])));
        if (!iExtra.iVol) { b.Zero(); return; }
        if (n <= 0) return;
        b.SetLength(len + n * 2);
        if (b.Length() < KAudioChunkBytes) return;
        ++iPending;
        TRAPD(err, iStream->WriteL(b));
        if (err != KErrNone)
            {
            --iPending; iLastErr = err; b.Zero();
            }
        else
            {
            ++iWrites;
            iNextBuf = (iNextBuf + 1) % KBufs;
            }
        }

    // Buang sisa buffer setelah berhenti atau kehabisan data
    void ResetAudio()
        {
        iPending = 0; 
        for (TInt i = 0; i < KBufs; ++i) iAudio[i].Zero();
        }

    void AudioInfo()
        {
        TBuf<100> t;
        t.Format(_L("buka %d, set %d, kirim %d, main %d, err %d, puncak %d"),
            iOpenErr, iPropErr, iWrites, iPlayed, iLastErr, iPeak);
        Note(t);
        }

    void LoadExtraL()
        {
        HBufC8* buf = ReadL(Path(_L("extra.bin")));
        if (buf && buf->Length() == sizeof(THmExtra)) Mem::Copy(&iExtra, buf->Ptr(), sizeof(THmExtra));
        delete buf;
        }

    void SaveExtraL()
        {
        TPckgC<THmExtra> p(iExtra);
        WriteL(_L("extra.bin"), p);
        }

    // Tangkap satu tombol untuk tiap tombol GBA
    void MapKeyL(TInt aCode)
        {
        if (aCode == EStdKeyDevice0 || aCode == EStdKeyDevice1 || aCode == EStdKeyApplication0
            || aCode == EStdKeyYes || aCode == EStdKeyNo) return;
        for (TInt i = 0; i < iMapStep; ++i) if (iNewMap[i] == aCode) return;
        iNewMap[iMapStep++] = aCode;
        if (iMapStep == 10)
            {
            iMapStep = -1;
            Mem::Copy(iExtra.iMap, iNewMap, sizeof(iNewMap));
            SaveExtraL();
            Note(_L("Tombol tersimpan"));
            }
        DrawNow();
        }

    static TInt Tick(TAny* aSelf) { static_cast<CHmView*>(aSelf)->Step(); return ETrue; }

    void Step()
        {
        if (iMapStep >= 0) return;
        // One emulation frame per tick. mGBA applies frameskip internally;
        // advancing extra frames here unnecessarily overloads the CPU.
        const TInt rendered = br_frame(iKeys);
        PlayAudio();
        // Do not scale, upload, or redraw frames that mGBA intentionally skipped.
        if (rendered)
            {
            Render();
            DrawNow();
            }
        ++iCount;
        if (iCount >= 600)   // sekitar 10 detik
            {
            iCount = 0;
            TRAP_IGNORE(FlushSaveL());
            User::ResetInactivityTime();
            }
        // CPeriodic mengatur interval 60 Hz. Jangan tidur di callback:
        // active scheduler harus bebas memproses callback pemutar audio MDA.
        }

    // 3:2 default, 4:3, or stretch to the full screen.
    TBool IsPortrait() const
        {
        if (iCfg.iOri == 1) return ETrue;
        if (iCfg.iOri == 2) return EFalse;
        // Auto mengikuti ukuran window aktual setelah Symbian selesai rotasi.
        const TSize size = Size();
        return (size.iHeight > size.iWidth);
        }

    void Render()
        {
        if (iGlesRenderer)
            {
            iGlesRenderer->Draw(br_video(), Size(), iCfg.iView, IsPortrait());
            return;
            }
        if (!iBmp) return;
        const TSize s = iBmp->SizeInPixels();
        TInt w = s.iWidth, h = s.iHeight;
        if (iCfg.iView != 2)
            {
            const TBool portrait = IsPortrait();
            const TInt ratioW = portrait ? ((iCfg.iView == 1) ? 3 : 2) : ((iCfg.iView == 1) ? 4 : 3);
            const TInt ratioH = portrait ? 4 : 3;
            if (s.iWidth * ratioH <= s.iHeight * ratioW)
                { w = s.iWidth; h = w * ratioH / ratioW; }
            else
                { h = s.iHeight; w = h * ratioW / ratioH; }
            }
        const TInt ox = (s.iWidth - w) / 2, oy = (s.iHeight - h) / 2;
        const TInt stepX = (240 << 16) / Max(w, 1);
        const TInt stepY = (160 << 16) / Max(h, 1);
        const TInt stride = CFbsBitmap::ScanLineLength(s.iWidth, EColor64K);
        iBmp->LockHeap();
        TUint8* base = reinterpret_cast<TUint8*>(iBmp->DataAddress());
        Mem::FillZ(base, stride * s.iHeight);
        const TUint16* src = br_video();
        const TBool portrait = (iCfg.iOri == 1);
        for (TInt y = 0; y < h; ++y)
            {
            TUint16* d = reinterpret_cast<TUint16*>(base + (oy + y) * stride) + ox;
            if (portrait)
                {
                const TInt sx = (y * 240) / Max(h, 1);
                for (TInt x = 0; x < w; ++x)
                    {
                    const TInt sy = 159 - (x * 160) / Max(w, 1);
                    *d++ = src[sy * 256 + sx];
                    }
                }
            else
                {
                const TInt sy = (y * stepY) >> 16;
                const TUint16* line = src + sy * 256;
                TInt fx = 0;
                for (TInt x = 0; x < w; ++x, fx += stepX) *d++ = line[fx >> 16];
                }
            }
        iBmp->UnlockHeap();
        }

    void Clear()
        {
        if (!iBmp) return;
        const TSize s = iBmp->SizeInPixels();
        iBmp->LockHeap();
        Mem::FillZ(iBmp->DataAddress(), CFbsBitmap::ScanLineLength(s.iWidth, EColor64K) * s.iHeight);
        iBmp->UnlockHeap();
        DrawNow();
        }

    void SizeChanged()
        {
        if (iGlesRenderer) iGlesRenderer->Resize(Size());
        delete iBmp; iBmp = new CFbsBitmap;
        if (iBmp && iBmp->Create(Size(), EColor64K) != KErrNone) { delete iBmp; iBmp = NULL; }
        Clear();
        }

    void Draw(const TRect&) const
        {
        if (iGlesRenderer) return;
        if (iBmp) SystemGc().BitBlt(TPoint(0, 0), iBmp);
        else SystemGc().Clear();
        if (iMapStep < 0) return;
        static const TText* const KNames[10] =
            { _S("A"), _S("B"), _S("SELECT"), _S("START"), _S("KANAN"), _S("KIRI"), _S("ATAS"), _S("BAWAH"), _S("R"), _S("L") };
        TBuf<40> text(_L("Tekan tombol untuk "));
        text.Append(TPtrC(KNames[iMapStep]));
        CWindowGc& gc = SystemGc();
        const CFont* font = CEikonEnv::Static()->NormalFont();
        gc.UseFont(font);
        gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        gc.SetBrushColor(KRgbBlack);
        gc.SetPenColor(KRgbWhite);
        TRect box(0, Size().iHeight / 2 - 20, Size().iWidth, Size().iHeight / 2 + 20);
        gc.DrawText(text, box, 20 + font->AscentInPixels() / 2, CGraphicsContext::ECenter);
        gc.DiscardFont();
        }

    TKeyResponse OfferKeyEventL(const TKeyEvent& aKey, TEventCode aType)
        {
        // bit tombol GBA: A B SELECT START KANAN KIRI ATAS BAWAH R L
        TUint bit = 0;
        if (iMapStep >= 0)
            {
            if (aType == EEventKeyDown) MapKeyL(aKey.iScanCode);
            return EKeyWasConsumed;
            }
        if (iExtra.iMap[0])
            {
            for (TInt i = 0; i < 10; ++i) if (iExtra.iMap[i] == aKey.iScanCode) bit = 1 << i;
            if (!bit) return EKeyWasNotConsumed;
            }
        else switch (aKey.iScanCode)
            {
            case EStdKeyDevice3: case EStdKeyEnter: case '5': case 'G': bit = 1; break;
            case EStdKeyBackspace: case '0': case 'M': case 'B': bit = 2; break;
            case '*': case EStdKeyNkpAsterisk: case EStdKeyLeftShift: bit = 4; break;
            case EStdKeyHash: case EStdKeySpace: bit = 8; break;
            case EStdKeyRightArrow: case '6': case 'H': bit = 16; break;
            case EStdKeyLeftArrow: case '4': case 'F': bit = 32; break;
            case EStdKeyUpArrow: case '2': case 'T': bit = 64; break;
            case EStdKeyDownArrow: case '8': case 'V': bit = 128; break;
            case '3': case 'Y': case 'P': bit = 256; break;
            case '1': case 'R': case 'Q': bit = 512; break;
            default: return EKeyWasNotConsumed;
            }
        if (aType == EEventKeyDown) iKeys |= bit;
        else if (aType == EEventKeyUp) iKeys &= ~bit;
        return EKeyWasConsumed;
        }

    TFileName Path(const TDesC& aName) const { TFileName p(iDir); p.Append(aName); return p; }

    HBufC8* ReadL(const TDesC& aPath)
        {
        RFile f;
        if (f.Open(iFs, aPath, EFileRead | EFileShareReadersOnly) != KErrNone) return NULL;
        CleanupClosePushL(f);
        TInt size = 0;
        User::LeaveIfError(f.Size(size));
        HBufC8* buf = HBufC8::NewLC(size);
        TPtr8 p = buf->Des();
        User::LeaveIfError(f.Read(p, size));
        CleanupStack::Pop(buf);
        CleanupStack::PopAndDestroy(&f);
        return buf;
        }

    // Tulis ke file sementara dulu agar save lama tidak rusak
    void WriteL(const TDesC& aName, const TDesC8& aData)
        {
        TFileName path = Path(aName), tmp = path;
        tmp.Append(_L(".tmp"));
        RFile f;
        User::LeaveIfError(f.Replace(iFs, tmp, EFileWrite));
        CleanupClosePushL(f);
        User::LeaveIfError(f.Write(aData));
        User::LeaveIfError(f.Flush());
        CleanupStack::PopAndDestroy(&f);
        iFs.Delete(path);
        User::LeaveIfError(iFs.Rename(tmp, path));
        }

    void FlushSaveL()
        {
        void* data = NULL;
        TInt size = br_save_clone(&data);
        if (size > 0 && data)
            {
            TPtrC8 p(static_cast<TUint8*>(data), size);
            TUint16 crc = 0; Mem::Crc(crc, p.Ptr(), p.Length());
            if (crc != iSavCrc)
                {
                TRAPD(err, WriteL(_L("game.sav"), p));
                if (!err) iSavCrc = crc;
                }
            }
        br_free(data);
        }

    void SaveStateL(TInt aSlot)
        {
        HBufC8* buf = HBufC8::NewMaxLC(br_state_size());
        TBuf<16> name; name.Format(_L("slot%d.st"), aSlot);
        if (!br_state_save(const_cast<TUint8*>(buf->Ptr()))) User::Leave(KErrGeneral);
        WriteL(name, *buf);
        CleanupStack::PopAndDestroy(buf);
        Note(_L("State tersimpan"));
        }

    void LoadStateL(TInt aSlot)
        {
        TBuf<16> name; name.Format(_L("slot%d.st"), aSlot);
        HBufC8* buf = ReadL(Path(name));
        if (!buf) { Note(_L("Slot masih kosong")); return; }
        TBool ok = buf->Length() == br_state_size() && br_state_load(buf->Ptr());
        delete buf;
        Note(ok ? _L("State dimuat") : _L("State gagal dimuat"));
        }

    // cheats.txt: satu kode per baris
    void LoadCheatsL()
        {
        HBufC8* buf = ReadL(Path(_L("cheats.txt")));
        if (!buf) return;
        TPtrC8 rest(*buf);
        while (rest.Length())
            {
            TInt nl = rest.Locate('\n');
            TPtrC8 line = nl < 0 ? rest : rest.Left(nl);
            rest.Set(nl < 0 ? TPtrC8() : rest.Mid(nl + 1));
            TBuf8<48> z;
            z.Copy(line.Left(Min(line.Length(), 47)));
            z.Trim();
            if (z.Length() && z[0] != '#') br_cheat_add(reinterpret_cast<const char*>(z.PtrZ()));
            }
        delete buf;
        }

    void AddCheatL()
        {
        TBuf<40> text;
        CAknTextQueryDialog* dlg = new (ELeave) CAknTextQueryDialog(text, CAknQueryDialog::ENoTone);
        if (!dlg->ExecuteLD(R_HM_QUERY)) return;
        TBuf8<48> z; z.Copy(text); z.Trim();
        if (!br_cheat_add(reinterpret_cast<const char*>(z.PtrZ()))) { Note(_L("Format kode salah")); return; }
        // simpan juga ke cheats.txt
        HBufC8* old = ReadL(Path(_L("cheats.txt")));
        TInt len = old ? old->Length() : 0;
        HBufC8* all = HBufC8::NewL(len + z.Length() + 2);
        if (old) all->Des().Copy(*old);
        all->Des().Append(z);
        all->Des().Append(_L8("\n"));
        delete old;
        CleanupStack::PushL(all);
        WriteL(_L("cheats.txt"), *all);
        CleanupStack::PopAndDestroy(all);
        }

    void LoadConfigL()
        {
        HBufC8* buf = ReadL(Path(_L("config.bin")));
        if (buf)
            {
            if (buf->Length() == sizeof(THmConfig))
                Mem::Copy(&iCfg, buf->Ptr(), sizeof(THmConfig));
            else if (buf->Length() == sizeof(THmConfigV1))
                {
                THmConfigV1 old;
                Mem::Copy(&old, buf->Ptr(), sizeof(old));
                iCfg.iOri = old.iOri; iCfg.iView = old.iView; iCfg.iSkip = old.iSkip;
                iCfg.iDynarec = 0; iCfg.iGles = 0;
                }
            }
        delete buf;
        }

    void SaveConfigL()
        {
        TPckgC<THmConfig> p(iCfg);
        WriteL(_L("config.bin"), p);
        }

    void Note(const TDesC& aText)
        {
        TRAP_IGNORE(CAknInformationNote* n = new (ELeave) CAknInformationNote(ETrue); n->ExecuteLD(aText));
        }

    RFs iFs;
    CPeriodic* iFrameTimer;
    CFbsBitmap* iBmp;
    CEglRenderer* iGlesRenderer;
    HBufC8* iRom;
    TFileName iDir;
    THmConfig iCfg;
    TUint iKeys;
    TInt iCount;
    TUint16 iSavCrc;
    TBool iRunning;
    CMdaAudioOutputStream* iStream;
    TMdaAudioDataSettings iSettings;
    TBuf8<8192> iAudio[KBufs];
    TInt iNextBuf, iPending;
    TInt iOpenErr, iPropErr, iWrites, iPlayed, iLastErr, iPeak;
    TBool iReady;
    THmExtra iExtra;
    TInt iMapStep;
    TInt iNewMap[10];
    };

class CHmAppUi : public CAknAppUi
    {
public:
    void ConstructL()
        {
        BaseConstructL(EAknEnableSkin);
        SetKeyBlockMode(ENoKeyBlock);   // bisa tekan beberapa tombol sekaligus
        iView = new (ELeave) CHmView;
        iView->SetMopParent(this);
        iView->ConstructL(ApplicationRect());
        AddToStackL(iView);
        iView->LoadRomL();
        ApplyOrientationL(iView->Orientation());
        }
    ~CHmAppUi()
        {
        if (iView) { RemoveFromStack(iView); delete iView; }
        }
private:
    void ApplyOrientationL(TInt aOri)
        {
        SetOrientationL(aOri == 1 ? EAppUiOrientationPortrait : aOri == 2 ? EAppUiOrientationLandscape : EAppUiOrientationUnspecified);
        }
    void HandleCommandL(TInt aCmd)
        {
        if (aCmd == EEikCmdExit) { Exit(); return; }
        if (aCmd == EAknSoftkeyExit)
            {
            iView->SetPaused(ETrue);
            CAknQueryDialog* dlg = CAknQueryDialog::NewL(CAknQueryDialog::ENoTone);
            if (dlg->ExecuteLD(R_HM_EXIT)) Exit();
            else iView->SetPaused(EFalse);
            return;
            }
        if (aCmd >= EHmOriAuto && aCmd <= EHmOriLand)
            {
            iView->SetOrientationL(aCmd - EHmOriAuto);
            ApplyOrientationL(aCmd - EHmOriAuto);
            return;
            }
        iView->CommandL(aCmd);
        }
    void HandleForegroundEventL(TBool aFore)
        {
        CAknAppUi::HandleForegroundEventL(aFore);
        if (iView) iView->SetPaused(!aFore);
        }
    void HandleResourceChangeL(TInt aType)
        {
        CAknAppUi::HandleResourceChangeL(aType);
        if (aType == KEikDynamicLayoutVariantSwitch && iView) iView->SetRect(ApplicationRect());
        }
    CHmView* iView;
    };

class CHmDocument : public CAknDocument
    {
public:
    CHmDocument(CEikApplication& aApp) : CAknDocument(aApp) {}
private:
    CEikAppUi* CreateAppUiL() { return new (ELeave) CHmAppUi; }
    };

class CHmApp : public CAknApplication
    {
private:
    TUid AppDllUid() const { return KUidHm; }
    CApaDocument* CreateDocumentL() { return new (ELeave) CHmDocument(*this); }
    };

LOCAL_C CApaApplication* NewApplication() { return new CHmApp; }
GLDEF_C TInt E32Main() { return EikStart::RunApplication(NewApplication); }

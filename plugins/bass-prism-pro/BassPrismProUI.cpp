// Bass Prism Pro pedal face for the desktop plugin.
// It draws the same pictures as the MOD pedal face, and only moves the plugin's controls:
// it never touches the sound engine.
#include "DistrhoUI.hpp"
#include "BassPrismProArt.hpp"
#include "BassPrismPath.hpp"
#include "T3KArt.hpp"
#include "T3KLink.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

START_NAMESPACE_DISTRHO

// All positions are in face units (the MOD face is 720 x 507); everything is scaled to the window size.
static const float kFaceW = 720.0f, kFaceH = 507.0f;

// knobs (x, y = top-left corner; size), taken from the MOD face
struct KnobSpot { uint32_t param; float x, y, size; };
static const KnobSpot kKnobs[] = {
    { kInGain,       16.345f, 141.019f, 74.0f }, { kGateThr,     109.624f, 145.898f, 49.0f },
    { kLowComp,     170.723f, 164.321f, 53.0f }, { kLowLevel,    236.870f, 164.321f, 53.0f },
    { kMidDrive,    304.237f, 164.931f, 53.0f }, { kMidLevel,    371.298f, 164.931f, 53.0f },
    { kHighDrive,   441.104f, 164.321f, 53.0f }, { kHighLevel,   510.604f, 164.321f, 53.0f },
    { kOutput,      623.193f, 139.738f, 79.0f },
    { kLowMidSplit,  26.551f, 282.300f, 67.0f }, { kMidHighSplit, 120.742f, 282.300f, 67.0f },
};

// EQ sliders (each 27 x 80)
static const float kFaderX[6] = { 240.298f, 281.938f, 323.821f, 365.765f, 407.648f, 449.074f };
static const float kFaderY = 284.708f, kFaderW = 27.0f, kFaderH = 80.0f;
static const float kFaderTravel = 64.0f;   // face units of mouse movement for the whole range

// on/off buttons: two pictures side by side (left = off, right = on)
enum ToggleArt { kArtLowMute, kArtMidMute, kArtHighMute, kArtGateOn, kArtFeed, kArtEqOn, kArtCabOn, kArtCabLow, kArtCount };
struct ToggleSpot { uint32_t param; int art; float x, y, w, h; };
static const ToggleSpot kToggles[] = {
    { kLowMute,  kArtLowMute,  212.159f, 175.580f, 36.579f, 36.579f },
    { kMidMute,  kArtMidMute,  347.502f, 175.580f, 36.579f, 36.579f },
    { kHighMute, kArtHighMute, 482.845f, 177.409f, 36.579f, 36.579f },
    { kGateOn,   kArtGateOn,   118.273f, 188.383f, 34.141f, 34.141f },
    { kFeed,     kArtFeed,      28.654f, 216.427f, 51.211f, 30.483f },
    { kEqOn,     kArtEqOn,     506.622f, 290.195f, 40.237f, 40.237f },
    { kCabOn,    kArtCabOn,    552.955f, 290.195f, 40.237f, 40.237f },
    { kCabLow,   kArtCabLow,   601.118f, 290.195f, 40.237f, 40.237f },
};
// the Feed switch also reacts to clicks on its DI and PRE-DRIVEN words
static const float kFeedHitX = 12.0f, kFeedHitY = 216.0f, kFeedHitW = 110.0f, kFeedHitH = 31.0f;

static const float kLedX = 347.502f, kLedY = 403.590f, kLedSize = 24.386f;
static const float kFootX = 333.785f, kFootY = 426.757f, kFootSize = 54.869f;
static const float kIrX = 652.024f, kIrY = 295.682f, kIrSize = 48.772f;
static const float kIrNameCX = 676.0f, kIrNameY = 346.7f, kIrNameW = 80.0f, kIrNameH = 11.0f;

// the menu of CAB IR SELECT, just above the button
static const float kMenuX = 404.0f, kMenuW = 304.0f, kMenuBottom = 291.0f, kMenuRowH = 22.0f, kMenuActionH = 27.0f;
static const int kMenuRows = 8;   // IRs shown at once
enum { kOnFiles = 1000000, kOnTone };
// TONE3000: the block that shows a TONE3000 IR, or what the link is doing (bottom right, next to the footswitch, on an
// empty part of the face). The block of a loaded IR fades out this long after the mouse leaves it; pointing at its
// place brings it back
static const double kBlockStay = 5.0, kBlockFadeOut = 0.8, kBlockFadeIn = 0.15;   // seconds
static const double kMouseGone = 15.0;   // no mouse movement for so long: the mouse may have left the window unnoticed
static const float kBlockX = 452.0f, kBlockY = 410.0f, kBlockW = 236.0f, kBlockH = 74.0f;
// the welcome window (shown before signing in) and the tone details window
static const float kSplashX = 150.0f, kSplashY = 118.0f, kSplashW = 420.0f, kSplashH = 250.0f;
static const float kInfoX = 90.0f, kInfoY = 70.0f, kInfoW = 540.0f, kInfoH = 360.0f;
static const float kRowH = 18.0f;   // one IR in the MODEL list

// control ranges (the same as the plugin's), in the order of the controls
struct Range { float min, max, def; bool log; };
static const Range kRanges[kParameterCount] = {
    { 0, 1, 0, false },          // Feed
    { -48, 12, 0, false },       // Input
    { 0, 1, 0, false },          // Gate on
    { -96, 0, -60, false },      // Gate threshold
    { 0, 1, 0, false }, { 0, 100, 50, false }, { -48, 0, -12, false },   // Low mute, comp, level
    { 0, 1, 0, false }, { 0, 100, 50, false }, { -48, 0, -12, false },   // Mid mute, drive, level
    { 0, 1, 0, false }, { 0, 100, 50, false }, { -48, 0, -12, false },   // High mute, drive, level
    { 70, 400, 200, true }, { 100, 2000, 800, true },                   // splits
    { 0, 1, 0, false },          // EQ on
    { -12, 12, 0, false }, { -12, 12, 0, false }, { -12, 12, 0, false },
    { -12, 12, 0, false }, { -12, 12, 0, false }, { -12, 12, 0, false },  // EQ bands
    { 0, 1, 1, false }, { 0, 1, 0, false },   // Cab (on), Low thru Cab (off)
    { -48, 12, 0, false },       // Output
    { 0, 1, 0, false },          // Bypass
};

static float toNorm(uint32_t p, float v)
{
    const Range& r = kRanges[p];
    float n = r.log ? std::log(v / r.min) / std::log(r.max / r.min) : (v - r.min) / (r.max - r.min);
    return n < 0.0f ? 0.0f : (n > 1.0f ? 1.0f : n);
}

static float fromNorm(uint32_t p, float n)
{
    const Range& r = kRanges[p];
    n = n < 0.0f ? 0.0f : (n > 1.0f ? 1.0f : n);
    return r.log ? r.min * std::pow(r.max / r.min, n) : r.min + n * (r.max - r.min);
}

static bool isFader(uint32_t p) { return p >= kEq100 && p <= kEq5000; }

struct Box {
    float x, y, w, h;
    bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

// where the parts of the TONE3000 windows are (face units), used for both drawing and clicking
static const Box kBlock = { kBlockX, kBlockY, kBlockW, kBlockH };
static const Box kBlockAction = { kBlockX + kBlockW - 58.0f, kBlockY + kBlockH - 22.0f, 52.0f, 17.0f };
static const Box kSplashClose = { kSplashX + kSplashW - 28.0f, kSplashY + 6.0f, 22.0f, 22.0f };
static const Box kSplashGo = { kSplashX + kSplashW / 2 - 75.0f, kSplashY + kSplashH - 66.0f, 150.0f, 28.0f };
static const Box kSplashLink = { kSplashX + kSplashW / 2 - 110.0f, kSplashY + kSplashH - 30.0f, 220.0f, 18.0f };
static const Box kInfoClose = { kInfoX + kInfoW - 28.0f, kInfoY + 6.0f, 22.0f, 22.0f };
static const Box kInfoImage = { kInfoX + 18.0f, kInfoY + 48.0f, 140.0f, 140.0f };
static const float kInfoColX = kInfoX + 176.0f, kInfoColW = kInfoW - 194.0f;
static const Box kInfoList = { kInfoColX, kInfoY + 178.0f, kInfoColW, kRowH * 7 };
static const Box kInfoView = { kInfoX + 18.0f, kInfoY + kInfoH - 40.0f, 150.0f, 26.0f };
static const Box kInfoBrowse = { kInfoX + 178.0f, kInfoY + kInfoH - 40.0f, 150.0f, 26.0f };
static const Box kInfoSignOut = { kInfoX + kInfoW - 108.0f, kInfoY + kInfoH - 40.0f, 90.0f, 26.0f };

class BassPrismProUI : public UI
{
public:
    BassPrismProUI()
        : UI()   // DPF opens the window at the default size, made bigger on high-resolution screens
    {
        for (uint32_t i = 0; i < kParameterCount; ++i) fValues[i] = kRanges[i].def;

        using namespace BassPrismProArt;
        fPanel = createImageFromMemory(panelData, panelSize, IMAGE_GENERATE_MIPMAPS);
        fKnob = createImageFromMemory(knobData, knobSize, IMAGE_GENERATE_MIPMAPS);
        fFader = createImageFromMemory(faderData, faderSize, IMAGE_GENERATE_MIPMAPS);
        fToggle[kArtLowMute] = createImageFromMemory(lowmuteData, lowmuteSize, IMAGE_GENERATE_MIPMAPS);
        fToggle[kArtMidMute] = createImageFromMemory(midmuteData, midmuteSize, IMAGE_GENERATE_MIPMAPS);
        fToggle[kArtHighMute] = createImageFromMemory(highmuteData, highmuteSize, IMAGE_GENERATE_MIPMAPS);
        fToggle[kArtGateOn] = createImageFromMemory(gateonData, gateonSize, IMAGE_GENERATE_MIPMAPS);
        fToggle[kArtFeed] = createImageFromMemory(feedData, feedSize, IMAGE_GENERATE_MIPMAPS);
        fToggle[kArtEqOn] = createImageFromMemory(eqonData, eqonSize, IMAGE_GENERATE_MIPMAPS);
        fToggle[kArtCabOn] = createImageFromMemory(cabonData, cabonSize, IMAGE_GENERATE_MIPMAPS);
        fToggle[kArtCabLow] = createImageFromMemory(cablowData, cablowSize, IMAGE_GENERATE_MIPMAPS);
        fLed = createImageFromMemory(ledData, ledSize, IMAGE_GENERATE_MIPMAPS);
        fFootDownImg = createImageFromMemory(footdownData, footdownSize, IMAGE_GENERATE_MIPMAPS);
        fIrDownImg = createImageFromMemory(irdownData, irdownSize, IMAGE_GENERATE_MIPMAPS);
        fFont = createFontFromMemory("barlow", BassPrismProArt::fontData, BassPrismProArt::fontSize, false);
        if (T3KArt::logoSize > 0) fT3kLogo = createImageFromMemory(T3KArt::logoData, T3KArt::logoSize, IMAGE_GENERATE_MIPMAPS);
        if (T3KArt::markSize > 0) fT3kMark = createImageFromMemory(T3KArt::markData, T3KArt::markSize, IMAGE_GENERATE_MIPMAPS);

        // keep the pedal's shape when the window is resized
        setGeometryConstraints(540, 380, true, false);
    }

protected:
    // the plugin (or the music program) changed a control: show it
    void parameterChanged(uint32_t index, float value) override
    {
        if (index < kParameterCount) { fValues[index] = value; repaint(); }
    }

    // the cabinet file changed (a project was opened, or a file was picked)
    void stateChanged(const char* key, const char* value) override
    {
        if (std::strcmp(key, "irfile") != 0) return;
        setCabPath(BassPrismPath::decode(value));
    }

    // the file window was closed: filename is null when it was cancelled
    void uiFileBrowserSelected(const char* filename) override
    {
        if (filename == nullptr) return;
        const std::string picked = filename, copy = T3K::addToLibrary(picked);   // keep a copy, so it stays in the IR menu
        const size_t slash = picked.find_last_of("/\\");
        if (slash != std::string::npos) fPickedDir = picked.substr(0, slash + 1);
        loadCab(copy.empty() ? picked.c_str() : copy.c_str());
    }

    // a few times a second: the TONE3000 link checks for the browser's answer and for finished downloads
    void uiIdle() override
    {
        fT3k.idle();
        const T3K::Link::Phase ph = fT3k.phase();
        if (ph == T3K::Link::kDone) {
            const std::string path = fT3k.resultPath();
            fT3k.clear();
            fShownPhase = T3K::Link::kIdle; fShownMsg.clear();
            loadCab(path.c_str());
            return;
        }
        const std::string msg = fT3k.message();
        if (ph != fShownPhase || msg != fShownMsg) { fShownPhase = ph; fShownMsg = msg; repaint(); }
        fadeBlock();
    }

    void onNanoDisplay() override
    {
        const float s = scale();

        if (fToneImgDirty) {
            fToneImgDirty = false;
            fToneImg.reset();
            if (!fToneImgBytes.empty()) {
                fToneImg.reset(new NanoImage(createImageFromMemory((const uchar*)fToneImgBytes.data(), (uint)fToneImgBytes.size(),
                                                                   IMAGE_GENERATE_MIPMAPS)));
                if (!fToneImg->isValid()) fToneImg.reset();   // a picture kind the pedal cannot show
            }
            fToneImgBytes.clear();
        }

        // the face
        beginPath();
        rect(0, 0, kFaceW * s, kFaceH * s);
        fillPaint(imagePattern(0, 0, kFaceW * s, kFaceH * s, 0, fPanel, 1.0f));
        fill();

        // knobs: pick the picture frame that matches the knob's position
        for (const KnobSpot& k : kKnobs)
            drawFrame(fKnob, BassPrismProArt::kKnobFrames, BassPrismProArt::kKnobColumns,
                      toNorm(k.param, fValues[k.param]), k.x * s, k.y * s, k.size * s, k.size * s);

        // EQ sliders: frame 0 = -12 dB (bottom)
        for (int b = 0; b < 6; ++b)
            drawFrame(fFader, BassPrismProArt::kFaderFrames, BassPrismProArt::kFaderColumns,
                      toNorm(kEq100 + b, fValues[kEq100 + b]), kFaderX[b] * s, kFaderY * s, kFaderW * s, kFaderH * s);

        // on/off buttons
        for (const ToggleSpot& t : kToggles)
            drawTwoFrames(fToggle[t.art], fValues[t.param] > 0.5f, t.x * s, t.y * s, t.w * s, t.h * s);

        // footswitch light: on when the pedal is working (not bypassed)
        drawTwoFrames(fLed, fValues[kBypass] < 0.5f, kLedX * s, kLedY * s, kLedSize * s, kLedSize * s);

        // footswitch and CAB IR SELECT look pushed in while held (their normal look is painted on the face)
        if (fFootDown) drawImage(fFootDownImg, kFootX * s, kFootY * s, kFootSize * s, kFootSize * s);
        if (fIrDown) drawImage(fIrDownImg, kIrX * s, kIrY * s, kIrSize * s, kIrSize * s);

        drawCabName(s);
        drawT3kBlock(s);

        // the control under the mouse (or being moved) shows its value in a small box under it
        if (fEdit >= 0) drawValueBox(s, (uint32_t)fEdit, true);
        else if (fDrag >= 0) drawValueBox(s, (uint32_t)fDrag, false);
        else if (fHover >= 0) drawValueBox(s, (uint32_t)fHover, false);

        if (fWindow == kMenuWindow) drawMenu(s);
        else if (fWindow == kSplashWindow) drawSplash(s);
        else if (fWindow == kInfoWindow) drawInfo(s);
    }

    bool onMouse(const MouseEvent& ev) override
    {
        const float s = scale();
        const float mx = ev.pos.getX() / s, my = ev.pos.getY() / s;
        // a menu or window is open: it takes every click
        if (fWindow != kNoWindow) {
            if (ev.press && ev.button == 1) clickWindow(mx, my);
            return true;
        }
        const bool onIr = onIrButton(mx, my);
        // right-click on CAB IR SELECT (or on the file name): take the cabinet file out
        if (ev.button == kMouseButtonRight && ev.press && onIr) { loadCab(""); return true; }
        if (ev.button != 1) return false;

        if (!ev.press) {
            if (fIrDown) {   // IR button released: open its menu
                fIrDown = false;
                repaint();
                if (onIr) openMenu();
                return true;
            }
            if (fFootDown) { fFootDown = false; repaint(); return true; }
            if (fDrag >= 0) {
                const uint32_t p = (uint32_t)fDrag;
                editParameter(p, false);
                fDrag = -1;
                // a click without moving opens the typing box
                if (!fDragMoved) openEdit(p);
                fHover = controlAt(mx, my);
                repaint();
                return true;
            }
            return false;
        }

        if (fEdit < 0 && clickT3k(mx, my)) return true;

        // buttons first (they sit close to some knobs)
        const int tog = toggleAt(mx, my);
        const int hit = tog >= 0 ? -1 : controlAt(mx, my);

        // double-click on a knob or slider: back to its starting value
        if (hit >= 0 && hit == fLastClickParam && ev.time - fLastClickTime < 400) {
            fEdit = -1;
            setValue((uint32_t)hit, kRanges[hit].def, true);
            fLastClickParam = -1;
            return true;
        }

        // typing a number, and clicked somewhere: keep what was typed
        if (fEdit >= 0) {
            commitEdit();
            if (hit < 0 && tog < 0) return true;
        }

        if (tog >= 0) { toggle((uint32_t)tog); fLastClickParam = -1; return true; }

        if (hit >= 0) {
            fLastClickParam = hit; fLastClickTime = ev.time;
            fDrag = hit; fDragStartY = fDragLastY = my; fDragMoved = false;
            editParameter((uint32_t)hit, true);
            repaint();
            return true;
        }
        fLastClickParam = -1;

        if (onIr) { fIrDown = true; repaint(); return true; }
        if (onCircle(mx, my, kFootX, kFootY, kFootSize)) {
            fFootDown = true;
            toggle(kBypass);
            return true;
        }
        return false;
    }

    // drag up or down to move a knob or slider; hold Shift (or Ctrl) for fine moves
    bool onMotion(const MotionEvent& ev) override
    {
        const float s = scale();
        fMouseTime = now();
        fOnBlock = fWindow == kNoWindow && fDrag < 0 && kBlock.has(ev.pos.getX() / s, ev.pos.getY() / s);
        if (fWindow == kMenuWindow) {
            const int h = menuAt(ev.pos.getX() / s, ev.pos.getY() / s);
            if (h != fMenuHover) { fMenuHover = h; repaint(); }
        }
        if (fWindow != kNoWindow) return true;
        if (fDrag < 0) {
            // not moving anything: just follow which control the mouse is over
            const float mx = ev.pos.getX() / s, my = ev.pos.getY() / s;
            const int h = toggleAt(mx, my) >= 0 ? -1 : controlAt(mx, my);
            if (h != fHover) { fHover = h; repaint(); }
            return false;
        }
        const float my = ev.pos.getY() / s;
        if (!fDragMoved) {
            if (std::fabs(my - fDragStartY) < 3.0f) return true;   // still a click, not a drag
            fDragMoved = true;
            fDragLastY = my;
            return true;
        }
        const float fine = (ev.mod & (kModifierShift | kModifierControl)) ? 0.1f : 1.0f;
        const float travel = isFader((uint32_t)fDrag) ? kFaderTravel : 180.0f;
        const float n = toNorm(fDrag, fValues[fDrag]) - (my - fDragLastY) / travel * fine;
        fDragLastY = my;
        setValue(fDrag, fromNorm(fDrag, n), false);
        return true;
    }

    // typing a number: digits, minus, plus, dot (or comma); Enter keeps it, Esc cancels, Backspace deletes
    bool onKeyboard(const KeyboardEvent& ev) override
    {
        if (fWindow != kNoWindow && ev.press && ev.key == kKeyEscape) { fWindow = kNoWindow; repaint(); return true; }
        if (fEdit < 0) return false;
        if (!ev.press) return true;
        const uint k = ev.key;
        if (k == kKeyEscape) { fEdit = -1; repaint(); return true; }
        if (k == '\r' || k == '\n' || k == 3) { commitEdit(); return true; }
        if (k == kKeyBackspace || k == kKeyDelete) {
            if (fEditFresh) fEditBuf[0] = 0;
            else if (const size_t n = std::strlen(fEditBuf)) fEditBuf[n - 1] = 0;
            fEditFresh = false;
            repaint();
            return true;
        }
        if ((k >= '0' && k <= '9') || k == '.' || k == ',' || k == '-' || k == '+') {
            if (fEditFresh) { fEditBuf[0] = 0; fEditFresh = false; }
            const size_t n = std::strlen(fEditBuf);
            if (n < sizeof(fEditBuf) - 1) { fEditBuf[n] = (k == ',') ? '.' : (char)k; fEditBuf[n + 1] = 0; }
            repaint();
            return true;
        }
        return true;   // while typing, other keys do nothing here
    }

    // the mouse wheel moves a knob or slider a little; hold Shift (or Ctrl) for very small steps
    bool onScroll(const ScrollEvent& ev) override
    {
        const float s = scale();
        if (fWindow == kMenuWindow) {   // scroll the IR menu
            fMenuTop = std::max(0, std::min(std::max(0, (int)fIrs.size() - kMenuRows), fMenuTop - (ev.delta.getY() > 0 ? 1 : -1)));
            fMenuHover = menuAt(ev.pos.getX() / s, ev.pos.getY() / s);
            repaint();
            return true;
        }
        if (fWindow == kInfoWindow) {   // scroll the MODEL list
            const int rows = (int)fTone.models.size(), maxTop = std::max(0, rows - 7);
            fListTop = std::max(0, std::min(maxTop, fListTop - (ev.delta.getY() > 0 ? 1 : -1)));
            repaint();
            return true;
        }
        if (fWindow != kNoWindow) return true;
        const int p = controlAt(ev.pos.getX() / s, ev.pos.getY() / s);
        if (p < 0) return false;
        fHover = p;
        const float step = (ev.mod & (kModifierShift | kModifierControl)) ? 0.002f : 0.02f;
        const float n = toNorm(p, fValues[p]) + (float)ev.delta.getY() * step;
        setValue((uint32_t)p, fromNorm(p, n), true);
        return true;
    }

private:
    float fValues[kParameterCount];
    NanoImage fPanel, fKnob, fFader, fToggle[kArtCount], fLed, fFootDownImg, fIrDownImg;
    FontId fFont = -1;

    // TONE3000
    T3K::Link fT3k;
    NanoImage fT3kLogo, fT3kMark;              // official TONE3000 logo and T3K mark
    std::unique_ptr<NanoImage> fToneImg;       // the picture of the TONE3000 tone that is loaded
    std::string fToneImgBytes;                 // ...its file, waiting to be turned into a picture
    bool fToneImgDirty = false;
    T3K::ToneInfo fTone;
    std::string fToneModel;                    // the IR (model) of that tone that is loaded
    float fBlockAlpha = 1.0f;                  // how visible the block is (1 = fully, 0 = faded out)
    double fBlockTime = 0, fMouseTime = 0, fFadeTime = 0;   // when the block was last needed, the mouse moved, the fade ran
    bool fOnBlock = false;                     // the mouse is over the block
    bool fToneShown = false;                   // the cabinet file came from TONE3000
    bool fToneMissing = false;                 // ...but it is not on this computer (project from another computer)
    enum { kNoWindow, kMenuWindow, kSplashWindow, kInfoWindow } fWindow = kNoWindow;
    std::vector<T3K::IrItem> fIrs;             // the IRs in the menu of the IR button
    int fMenuTop = 0, fMenuHover = -1;         // first IR shown, and the part under the mouse
    std::string fPickedDir;                    // the folder of the last file picked with "Browse your files"
    int fListTop = 0;                          // first IR shown in the MODEL list
    T3K::Link::Phase fShownPhase = T3K::Link::kIdle;
    std::string fShownMsg;
    std::string fCabPath, fCabLabel = "no IR loaded";   // the cabinet file (full path), and the name shown on the face
    bool fIrDown = false;      // CAB IR SELECT held down
    bool fFootDown = false;    // footswitch held down
    int fDrag = -1;            // the knob or slider being moved, or -1
    int fHover = -1;           // the knob or slider the mouse is over, or -1
    float fDragStartY = 0.0f, fDragLastY = 0.0f;
    bool fDragMoved = false;
    int fEdit = -1;            // the control whose number is being typed, or -1
    char fEditBuf[12] = {};
    bool fEditFresh = false;   // true until the first key: the first key replaces the old number
    int fLastClickParam = -1;
    uint fLastClickTime = 0;

    float scale() const { return (float)getWidth() / kFaceW; }

    static bool inside(float x, float y, float rx, float ry, float rw, float rh)
    {
        return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
    }

    // inside the round area of a w x w square at (x, y)
    static bool onCircle(float px, float py, float x, float y, float w, float shrink = 0.5f)
    {
        const float cx = x + w / 2, cy = y + w / 2, r = w * shrink;
        return (px - cx) * (px - cx) + (py - cy) * (py - cy) <= r * r;
    }

    // which knob or slider is at this point of the face (or -1)
    static int controlAt(float x, float y)
    {
        for (const KnobSpot& k : kKnobs)
            if (onCircle(x, y, k.x, k.y, k.size, 0.48f)) return (int)k.param;
        for (int b = 0; b < 6; ++b)
            if (inside(x, y, kFaderX[b] - 3.0f, kFaderY, kFaderW + 6.0f, kFaderH)) return (int)(kEq100 + b);
        return -1;
    }

    // which on/off button is at this point (or -1)
    static int toggleAt(float x, float y)
    {
        for (const ToggleSpot& t : kToggles) {
            if (t.param == kFeed) { if (inside(x, y, kFeedHitX, kFeedHitY, kFeedHitW, kFeedHitH)) return (int)t.param; }
            else if (onCircle(x, y, t.x, t.y, t.w, 0.5f)) return (int)t.param;
        }
        return -1;
    }

    bool onIrButton(float x, float y) const
    {
        return onCircle(x, y, kIrX, kIrY, kIrSize, 0.5f)
            || inside(x, y, kIrNameCX - kIrNameW / 2, kIrNameY, kIrNameW, kIrNameH);
    }

    void browseCab()
    {
        FileBrowserOptions opts;
        opts.title = "Bass Prism Pro: pick a cabinet IR (.wav)";
        std::string dir;
        const size_t slash = fCabPath.find_last_of("/\\");
        if (!fPickedDir.empty()) dir = fPickedDir;
        else if (slash != std::string::npos && !fToneShown && fCabPath.compare(0, slash, T3K::libraryDir()) != 0) dir = fCabPath.substr(0, slash + 1);
        if (!dir.empty()) opts.startDir = dir.c_str();
        openFileBrowser(opts);
    }

    // send the file to the sound engine ("" = no cabinet) and show its name
    void loadCab(const char* path)
    {
        setState("irfile", BassPrismPath::encode(path).c_str());
        setCabPath(path);
    }

    void setCabPath(const std::string& path)
    {
        fCabPath = path;
        if (path.empty()) fCabLabel = "no IR loaded";
        else {
            const size_t slash = path.find_last_of("/\\");
            fCabLabel = slash == std::string::npos ? path : path.substr(slash + 1);
            FILE* const f = BassPrismPath::openRead(path.c_str());
            char h[12] = {};
            const bool opened = f != nullptr;
            const bool wav = opened && std::fread(h, 1, 12, f) == 12
                          && std::memcmp(h, "RIFF", 4) == 0 && std::memcmp(h + 8, "WAVE", 4) == 0;
            if (opened) std::fclose(f);
            if (!opened) fCabLabel = "IR file not found";
            else if (!wav) fCabLabel = "IR not loaded";
        }
        updateTone();
        repaint();
    }

    // send a new value to the plugin (and the music program, for automation)
    void setValue(uint32_t p, float v, bool wholeGesture)
    {
        if (wholeGesture) editParameter(p, true);
        fValues[p] = v;
        setParameterValue(p, v);
        if (wholeGesture) editParameter(p, false);
        repaint();
    }

    void toggle(uint32_t p) { setValue(p, fValues[p] > 0.5f ? 0.0f : 1.0f, true); }

    static bool isDb(uint32_t p)
    {
        return p == kInGain || p == kGateThr || p == kOutput || p == kLowLevel || p == kMidLevel || p == kHighLevel || isFader(p);
    }
    static bool isSigned(uint32_t p) { return p == kInGain || p == kOutput || isFader(p); }   // shown with + when above 0
    static bool isLevel(uint32_t p) { return p == kLowLevel || p == kMidLevel || p == kHighLevel || p == kGateThr; }

    static const char* unitOf(uint32_t p)
    {
        if (isDb(p)) return "dB";
        if (p == kLowMidSplit || p == kMidHighSplit) return "Hz";
        return "%";
    }

    // the number, written the way people read it: 62 %, -12.0 dB, +3.0 dB, 250 Hz
    void formatNumber(uint32_t p, char* buf, size_t n) const
    {
        float v = fValues[p];
        if (isDb(p)) {
            if (std::fabs(v) < 0.05f) v = 0.0f;
            std::snprintf(buf, n, isSigned(p) && v > 0.0f ? "+%.1f" : "%.1f", v);
        } else std::snprintf(buf, n, "%d", (int)std::lround(v));
    }

    void openEdit(uint32_t p)
    {
        formatNumber(p, fEditBuf, sizeof(fEditBuf));
        fEdit = (int)p;
        fEditFresh = true;
        repaint();
    }

    // use the typed number (kept inside the range); nothing typed = no change
    void commitEdit()
    {
        if (fEdit < 0) return;
        const uint32_t p = (uint32_t)fEdit;
        fEdit = -1;
        char* end = nullptr;
        float v = std::strtof(fEditBuf, &end);
        if (end != fEditBuf) {
            // the Level and Gate knobs only go below 0 dB, so "6" means -6 dB
            if (isLevel(p) && v > 0.0f) v = -v;
            const Range& r = kRanges[p];
            v = v < r.min ? r.min : (v > r.max ? r.max : v);
            setValue(p, v, true);
        }
        repaint();
    }

    // where the value box goes: centred just under the knob or slider
    static void boxSpot(uint32_t p, float& cx, float& top)
    {
        for (const KnobSpot& k : kKnobs)
            if (k.param == p) { cx = k.x + k.size / 2; top = k.y + k.size + 1.0f; return; }
        const int b = (int)p - kEq100;
        cx = kFaderX[b] + kFaderW / 2; top = kFaderY + kFaderH + 1.0f;
    }

    // a small dark box with the value (or the typing box, with a cursor)
    void drawValueBox(float s, uint32_t p, bool editing)
    {
        char num[16];
        if (editing) std::snprintf(num, sizeof(num), "%s", fEditBuf);
        else formatNumber(p, num, sizeof(num));
        const char* unit = unitOf(p);

        fontFaceId(fFont);
        fontSize(12.0f * s);
        textLetterSpacing(0.3f * s);
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        Rectangle<float> bn, bu;
        textBounds(0, 0, num[0] ? num : " ", nullptr, bn);
        textBounds(0, 0, unit, nullptr, bu);
        const float numW = num[0] ? bn.getWidth() : 0.0f, gap = 3.0f * s;
        const float total = numW + gap + bu.getWidth();

        float cx, top;
        boxSpot(p, cx, top);
        const float pw = std::max(total + 12.0f * s, 40.0f * s), ph = 16.0f * s;
        float px = cx * s - pw / 2;
        px = std::max(2.0f * s, std::min(px, kFaceW * s - pw - 2.0f * s));   // keep it on the face
        const float py = top * s;
        beginPath();
        roundedRect(px, py, pw, ph, 3.0f * s);
        fillColor(Color(14, 14, 15, 0.92f));
        fill();
        strokeColor(editing ? Color(200, 182, 148, 0.8f) : Color(200, 182, 148, 0.35f));
        strokeWidth(1.0f * s);
        stroke();

        const float tx = px + (pw - total) / 2, ty = py + ph / 2 + 0.5f * s;
        if (editing && fEditFresh && numW > 0) {   // the old number is "selected": the first key replaces it
            beginPath();
            rect(tx - 1.5f * s, ty - 6.5f * s, numW + 3.0f * s, 13.0f * s);
            fillColor(Color(90, 120, 140, 0.75f));
            fill();
        }
        fillColor(Color(232, 222, 200));
        if (num[0]) text(tx, ty, num, nullptr);
        if (editing && !fEditFresh) {   // typing cursor
            beginPath();
            rect(tx + numW + 0.5f * s, ty - 6.0f * s, 1.2f * s, 12.0f * s);
            fill();
        }
        fillColor(Color(200, 182, 148, 0.75f));
        text(tx + numW + gap, ty, unit, nullptr);
    }

    // one frame of a picture grid (frames left to right, then the next row)
    void drawFrame(const NanoImage& img, int frames, int cols, float norm, float x, float y, float w, float h)
    {
        const int rows = (frames + cols - 1) / cols;
        const int fr = (int)std::lround(norm * (frames - 1));
        beginPath();
        rect(x, y, w, h);
        fillPaint(imagePattern(x - (fr % cols) * w, y - (fr / cols) * h, cols * w, rows * h, 0, img, 1.0f));
        fill();
    }

    // a picture with two frames side by side: left = off, right = on
    void drawTwoFrames(const NanoImage& img, bool on, float x, float y, float w, float h)
    {
        beginPath();
        rect(x, y, w, h);
        fillPaint(imagePattern(x - (on ? w : 0.0f), y, 2 * w, h, 0, img, 1.0f));
        fill();
    }

    void drawImage(const NanoImage& img, float x, float y, float w, float h)
    {
        beginPath();
        rect(x, y, w, h);
        fillPaint(imagePattern(x, y, w, h, 0, img, 1.0f));
        fill();
    }

    // the cabinet file name, under CAB IR SELECT; a long name is cut with "..."
    void drawCabName(float s)
    {
        fontFaceId(fFont);
        fontSize(8.5f * s);
        textLetterSpacing(0.2f * s);
        textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
        std::string t = fCabLabel;
        Rectangle<float> b;
        textBounds(0, 0, t.c_str(), nullptr, b);
        bool cut = false;
        while (b.getWidth() > kIrNameW * s && !t.empty()) {
            // drop one whole letter (an accented letter takes more than one byte)
            do { const unsigned char c = (unsigned char)t.back(); t.pop_back(); if ((c & 0xC0) != 0x80) break; } while (!t.empty());
            cut = true;
            textBounds(0, 0, (t + "\xE2\x80\xA6").c_str(), nullptr, b);
        }
        if (cut) t += "\xE2\x80\xA6";
        const float x = kIrNameCX * s, y = (kIrNameY + kIrNameH / 2) * s;
        fontBlur(2.0f * s);
        fillColor(Color(0, 0, 0, 0.8f));
        text(x, y, t.c_str(), nullptr);
        fontBlur(0.0f);
        fillColor(Color(0, 0, 0, 1.0f));
        text(x, y + 1.0f * s, t.c_str(), nullptr);
        fillColor(Color(200, 182, 148, 0.9f));
        text(x, y, t.c_str(), nullptr);
    }

    // ---------------------------------------------------------------- TONE3000

    // the cabinet file changed: is it an IR from TONE3000? Then read what we know about its tone.
    void updateTone()
    {
        std::string toneId, modelId;
        fToneShown = !fCabPath.empty() && T3K::parseIrPath(fCabPath, toneId, modelId);
        if (!fToneShown) return;
        showBlock();
        fToneModel = modelId;
        fToneMissing = !T3K::fileExists(fCabPath);
        if (!T3K::loadTone(toneId, fTone)) {   // a project from another computer: only the numbers are known
            fTone = T3K::ToneInfo();
            fTone.id = toneId;
        }
        // the picture is made at the next drawing (pictures can only be made while the face is drawing)
        fToneImgBytes.clear();
        if (fTone.imagePath.empty() || !T3K::readFile(fTone.imagePath, fToneImgBytes, 16u << 20)) fToneImgBytes.clear();
        fToneImgDirty = true;
        const std::string name = modelName();
        if (!name.empty() && !fToneMissing) fCabLabel = name;
        fListTop = 0;
        for (size_t i = 0; i < fTone.models.size(); ++i)
            if (fTone.models[i].first == fToneModel) fListTop = std::max(0, std::min((int)i - 3, (int)fTone.models.size() - 7));
    }

    std::string modelName() const
    {
        for (const auto& m : fTone.models) if (m.first == fToneModel) return m.second;
        return std::string();
    }

    std::string toneTitle() const { return fTone.title.empty() ? std::string("TONE3000 tone") : fTone.title; }

    static double now()   // seconds
    {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    void showBlock() { fBlockAlpha = 1.0f; fBlockTime = now(); }

    // the block of a loaded IR fades out when nobody looks at it. Messages never fade: they need an answer
    void fadeBlock()
    {
        const double t = now(), dt = t - fFadeTime;
        fFadeTime = t;
        if (!fToneShown || dt > 1.0) return;
        const bool hover = fOnBlock && t - fMouseTime < kMouseGone;
        if (hover || fToneMissing || fWindow == kInfoWindow || fShownPhase != T3K::Link::kIdle) fBlockTime = t;
        const bool show = t - fBlockTime < kBlockStay;
        const float a = show ? std::min(1.0f, fBlockAlpha + (float)(dt / kBlockFadeIn))
                             : std::max(0.0f, fBlockAlpha - (float)(dt / kBlockFadeOut));
        if (a != fBlockAlpha) { fBlockAlpha = a; repaint(); }
    }

    bool linkBusy() const
    {
        const T3K::Link::Phase ph = fT3k.phase();
        return ph == T3K::Link::kBrowser || ph == T3K::Link::kWorking;
    }

    void startBrowse()
    {
        if (fT3k.phase() == T3K::Link::kBrowser) fT3k.cancel();   // open the browser again
        if (!T3K::signedIn()) { fWindow = kSplashWindow; repaint(); return; }   // welcome window first
        fT3k.clear();
        fT3k.browse();
        repaint();
    }

    // clicks on the TONE3000 block; true = handled
    bool clickT3k(float x, float y)
    {
        const T3K::Link::Phase ph = fT3k.phase();
        const bool status = ph == T3K::Link::kBrowser || ph == T3K::Link::kWorking
                         || (ph == T3K::Link::kFailed && !fT3k.message().empty());
        if (status && kBlock.has(x, y)) {
            if (kBlockAction.has(x, y)) {
                if (ph == T3K::Link::kFailed) fT3k.clear(); else fT3k.cancel();
                repaint();
            }
            return true;
        }
        if (!status && fToneShown && kBlock.has(x, y)) {
            if (fBlockAlpha < 0.5f) { showBlock(); repaint(); return true; }   // faded out: only bring it back
            if (fToneMissing) { fT3k.clear(); fT3k.load(fTone.id, fToneModel); }   // get it again
            else { fWindow = kInfoWindow; fHover = -1; }
            repaint();
            return true;
        }
        return false;
    }

    void clickWindow(float x, float y)
    {
        if (fWindow == kMenuWindow) { clickMenu(x, y); return; }
        if (fWindow == kSplashWindow) {
            if (kSplashClose.has(x, y)) fWindow = kNoWindow;
            else if (kSplashGo.has(x, y)) { fWindow = kNoWindow; fT3k.clear(); fT3k.browse(); }
            else if (kSplashLink.has(x, y)) T3K::openInBrowser(T3K::kSite);
            else if (!Box { kSplashX, kSplashY, kSplashW, kSplashH }.has(x, y)) fWindow = kNoWindow;
            repaint();
            return;
        }
        if (kInfoClose.has(x, y) || !Box { kInfoX, kInfoY, kInfoW, kInfoH }.has(x, y)) { fWindow = kNoWindow; repaint(); return; }
        if (kInfoView.has(x, y)) {
            const std::string url = fTone.url.compare(0, 8, "https://") == 0 ? fTone.url : std::string(T3K::kSite);
            T3K::openInBrowser(url);
            return;
        }
        if (kInfoBrowse.has(x, y)) { fWindow = kNoWindow; startBrowse(); return; }
        if (kInfoSignOut.has(x, y) && T3K::signedIn()) { T3K::signOut(); repaint(); return; }
        if (kInfoList.has(x, y) && !linkBusy()) {
            const int row = fListTop + (int)((y - kInfoList.y) / kRowH);
            if (row >= 0 && row < (int)fTone.models.size() && fTone.models[(size_t)row].first != fToneModel) {
                fT3k.clear();
                fT3k.load(fTone.id, fTone.models[(size_t)row].first);
                repaint();
            }
        }
    }

    // a text cut with "..." to fit maxW (with the font already set)
    std::string fitText(const std::string& in, float maxW)
    {
        std::string t = in;
        Rectangle<float> b;
        textBounds(0, 0, t.c_str(), nullptr, b);
        bool cut = false;
        while (b.getWidth() > maxW && !t.empty()) {
            do { const unsigned char c = (unsigned char)t.back(); t.pop_back(); if ((c & 0xC0) != 0x80) break; } while (!t.empty());
            cut = true;
            textBounds(0, 0, (t + "\xE2\x80\xA6").c_str(), nullptr, b);
        }
        return cut ? t + "\xE2\x80\xA6" : t;
    }

    void label(float s, float x, float y, const std::string& t, float size, const Color& c, int align, float maxW)
    {
        fontFaceId(fFont);
        fontSize(size * s);
        textLetterSpacing(0.2f * s);
        textAlign(align | ALIGN_MIDDLE);
        fillColor(c);
        const std::string f = fitText(t, maxW * s);
        text(x * s, y * s, f.c_str(), nullptr);
    }

    // a picture fitted inside a box, keeping its shape (align: 0 left, 1 centre, 2 right); returns its width
    float drawFitted(const NanoImage& img, float x, float y, float w, float h, int align)
    {
        const Size<uint> sz = img.getSize();
        if (!img.isValid() || sz.getWidth() == 0 || sz.getHeight() == 0) return 0.0f;
        const float k = std::min(w / sz.getWidth(), h / sz.getHeight());
        const float dw = sz.getWidth() * k, dh = sz.getHeight() * k;
        const float dx = align == 1 ? x + (w - dw) / 2 : align == 2 ? x + w - dw : x, dy = y + (h - dh) / 2;
        beginPath();
        rect(dx, dy, dw, dh);
        fillPaint(imagePattern(dx, dy, dw, dh, 0, img, 1.0f));
        fill();
        return dw;
    }

    // the T3K mark (official file), h tall; returns its width. A plain stand-in only if the file is missing.
    float drawMark(float s, float x, float y, float h)
    {
        if (fT3kMark.isValid()) return drawFitted(fT3kMark, x * s, y * s, h * 3.0f * s, h * s, 0) / s;
        label(s, x, y + h / 2, "T3K", h * 0.9f, Color(250, 220, 60), ALIGN_LEFT, h * 3.0f);
        return h * 2.0f;
    }

    float drawLogo(float s, float x, float y, float h, int align, float maxW)
    {
        if (fT3kLogo.isValid()) return drawFitted(fT3kLogo, x * s, y * s, maxW * s, h * s, align) / s;
        label(s, align == 1 ? x + maxW / 2 : x, y + h / 2, "TONE3000", h * 0.9f, Color(250, 220, 60), align == 1 ? ALIGN_CENTER : ALIGN_LEFT, maxW);
        return h * 5.0f;
    }

    void panel(float s, const Box& b, float radius, float alpha)
    {
        beginPath();
        roundedRect(b.x * s, b.y * s, b.w * s, b.h * s, radius * s);
        fillColor(Color(16, 16, 18, alpha));
        fill();
        strokeColor(Color(200, 182, 148, 0.45f));
        strokeWidth(1.0f * s);
        stroke();
    }

    void button(float s, const Box& b, const char* t, bool strong)
    {
        beginPath();
        roundedRect(b.x * s, b.y * s, b.w * s, b.h * s, b.h / 2 * s);
        fillColor(strong ? Color(232, 222, 200, 0.95f) : Color(30, 30, 33, 0.95f));
        fill();
        strokeColor(Color(200, 182, 148, strong ? 0.9f : 0.55f));
        strokeWidth(1.0f * s);
        stroke();
        label(s, b.x + b.w / 2, b.y + b.h / 2 + 0.5f, t, 11.0f, strong ? Color(20, 20, 22) : Color(232, 222, 200), ALIGN_CENTER, b.w - 10.0f);
    }

    void closeCross(float s, const Box& b)
    {
        const float cx = (b.x + b.w / 2) * s, cy = (b.y + b.h / 2) * s, r = 5.0f * s;
        beginPath();
        moveTo(cx - r, cy - r); lineTo(cx + r, cy + r);
        moveTo(cx + r, cy - r); lineTo(cx - r, cy + r);
        strokeColor(Color(232, 222, 200, 0.85f));
        strokeWidth(1.6f * s);
        stroke();
    }

    // the tone picture, filling a rounded square (a dark square with the T3K mark if there is no picture)
    void tonePicture(float s, const Box& b)
    {
        beginPath();
        roundedRect(b.x * s, b.y * s, b.w * s, b.h * s, 4.0f * s);
        if (fToneImg && fToneImg->isValid()) {
            const Size<uint> sz = fToneImg->getSize();
            const float k = std::max(b.w / sz.getWidth(), b.h / sz.getHeight());
            const float dw = sz.getWidth() * k, dh = sz.getHeight() * k;
            fillPaint(imagePattern((b.x + (b.w - dw) / 2) * s, (b.y + (b.h - dh) / 2) * s, dw * s, dh * s, 0, *fToneImg, 1.0f));
            fill();
        } else {
            fillColor(Color(38, 38, 42));
            fill();
            const float h = b.h * 0.22f;
            drawMark(s, b.x + (b.w - h * 2.9f) / 2, b.y + (b.h - h) / 2, h);
        }
    }

    // the menu of the IR button: the IRs on this computer, then "Browse your files" and "Browse TONE3000"
    int menuRows() const { return std::max(1, std::min(kMenuRows, (int)fIrs.size())); }
    Box menuBox() const { const float h = menuRows() * kMenuRowH + 2 * kMenuActionH + 20.0f; return { kMenuX, kMenuBottom - h, kMenuW, h }; }
    Box menuList() const { const Box b = menuBox(); return { b.x + 6.0f, b.y + 6.0f, b.w - 12.0f, menuRows() * kMenuRowH }; }
    Box menuFiles() const { const Box l = menuList(); return { l.x, l.y + l.h + 8.0f, l.w, kMenuActionH }; }
    Box menuTone() const { const Box f = menuFiles(); return { f.x, f.y + f.h, f.w, kMenuActionH }; }

    // the part of the menu at this point: 0, 1, 2... = an IR, kOnFiles, kOnTone, or -1
    int menuAt(float x, float y) const
    {
        if (menuFiles().has(x, y)) return kOnFiles;
        if (menuTone().has(x, y)) return kOnTone;
        const Box l = menuList();
        if (!l.has(x, y)) return -1;
        const int i = fMenuTop + (int)((y - l.y) / kMenuRowH);
        return i < (int)fIrs.size() ? i : -1;
    }

    void openMenu()
    {
        fIrs = T3K::listIrs();
        fMenuTop = 0;
        for (size_t i = 0; i < fIrs.size(); ++i)
            if (fIrs[i].path == fCabPath) fMenuTop = (int)i - kMenuRows / 2;
        fMenuTop = std::max(0, std::min(fMenuTop, (int)fIrs.size() - kMenuRows));
        fMenuHover = -1;
        fHover = -1;
        fWindow = kMenuWindow;
        repaint();
    }

    void clickMenu(float x, float y)
    {
        const int at = menuAt(x, y);
        if (at < 0 && menuBox().has(x, y)) return;   // between the rows
        fWindow = kNoWindow;
        repaint();
        if (at == kOnFiles) browseCab();
        else if (at == kOnTone) startBrowse();
        else if (at >= 0) { const std::string path = fIrs[(size_t)at].path; loadCab(path.c_str()); }
    }

    void menuHighlight(float s, const Box& b, float alpha)
    {
        beginPath();
        roundedRect(b.x * s, (b.y + 1.0f) * s, b.w * s, (b.h - 2.0f) * s, 4.0f * s);
        fillColor(Color(200, 182, 148, alpha));
        fill();
    }

    void drawMenu(float s)
    {
        panel(s, menuBox(), 8.0f, 0.97f);
        const Box l = menuList(), f = menuFiles(), t = menuTone();
        const int count = (int)fIrs.size();
        const bool scrolls = count > kMenuRows;
        if (count == 0) label(s, l.x + 8.0f, l.y + l.h / 2, "No IRs yet", 11.5f, Color(150, 144, 132), ALIGN_LEFT, l.w - 20.0f);
        for (int r = 0; r < kMenuRows && fMenuTop + r < count; ++r) {
            const int i = fMenuTop + r;
            const T3K::IrItem& it = fIrs[(size_t)i];
            const bool cur = it.path == fCabPath;
            const Box row = { l.x, l.y + r * kMenuRowH, l.w - (scrolls ? 10.0f : 0.0f), kMenuRowH };
            if (cur || fMenuHover == i) menuHighlight(s, row, cur ? 0.28f : 0.14f);
            const float my = row.y + row.h / 2 + 0.5f;
            const bool own = it.tone.empty();
            label(s, row.x + 10.0f, my, it.name, 11.5f, cur ? Color(250, 242, 224) : Color(222, 214, 198), ALIGN_LEFT,
                  own ? row.w - 20.0f : row.w * 0.5f - 14.0f);
            if (!own) label(s, row.x + row.w - 10.0f, my, it.tone, 10.0f, Color(170, 160, 142), ALIGN_RIGHT, row.w * 0.5f - 10.0f);
        }
        if (scrolls) {   // where we are in the list
            const float h = l.h * kMenuRows / count, y = l.y + (l.h - h) * fMenuTop / (count - kMenuRows);
            beginPath();
            roundedRect((l.x + l.w - 6.0f) * s, y * s, 4.0f * s, h * s, 2.0f * s);
            fillColor(Color(200, 182, 148, 0.5f));
            fill();
        }
        beginPath();
        rect(l.x * s, (f.y - 4.5f) * s, l.w * s, 1.0f * s);
        fillColor(Color(200, 182, 148, 0.35f));
        fill();
        if (fMenuHover == kOnFiles) menuHighlight(s, f, 0.14f);
        if (fMenuHover == kOnTone) menuHighlight(s, t, 0.14f);
        label(s, f.x + 10.0f, f.y + f.h / 2 + 0.5f, "Browse your files...", 12.0f, Color(240, 232, 214), ALIGN_LEFT, f.w - 20.0f);
        label(s, t.x + 10.0f, t.y + t.h / 2 + 0.5f, "Browse TONE3000", 12.0f, Color(240, 232, 214), ALIGN_LEFT, t.w - 70.0f);
        drawMark(s, t.x + t.w - 10.0f - 11.0f * 2.94f, t.y + (t.h - 11.0f) / 2, 11.0f);
    }

    // bottom right: what the link is doing, or the TONE3000 IR that is loaded
    void drawT3kBlock(float s)
    {
        const T3K::Link::Phase ph = fT3k.phase();
        const std::string msg = fT3k.message();
        const Box& b = kBlock;
        if (ph == T3K::Link::kBrowser || ph == T3K::Link::kWorking || (ph == T3K::Link::kFailed && !msg.empty())) {
            panel(s, b, 5.0f, 0.9f);
            drawMark(s, b.x + 10.0f, b.y + 10.0f, 12.0f);
            fontFaceId(fFont);
            fontSize(11.0f * s);
            textLetterSpacing(0.2f * s);
            textLineHeight(1.15f);
            textAlign(ALIGN_LEFT | ALIGN_TOP);
            fillColor(ph == T3K::Link::kFailed ? Color(240, 170, 140) : Color(232, 222, 200));
            const std::string t = ph == T3K::Link::kWorking ? msg + "\xE2\x80\xA6" : msg;
            textBox((b.x + 10.0f) * s, (b.y + 28.0f) * s, (b.w - 20.0f) * s, t.c_str(), nullptr);
            label(s, kBlockAction.x + kBlockAction.w - 4.0f, kBlockAction.y + kBlockAction.h / 2, ph == T3K::Link::kFailed ? "OK" : "CANCEL",
                  10.0f, Color(200, 182, 148), ALIGN_RIGHT, kBlockAction.w);
            return;
        }
        if (!fToneShown || fBlockAlpha <= 0.0f) return;
        save();
        globalAlpha(fBlockAlpha);
        drawToneBlock(s);
        restore();
    }

    void drawToneBlock(float s)
    {
        const Box& b = kBlock;
        panel(s, b, 5.0f, 0.88f);
        const Box pic = { b.x + 6.0f, b.y + 6.0f, b.h - 12.0f, b.h - 12.0f };
        tonePicture(s, pic);
        // the T3K mark on the block: this IR comes from TONE3000
        const float tx = pic.x + pic.w + 9.0f, tw = b.x + b.w - tx - 8.0f;
        drawMark(s, b.x + b.w - 8.0f - 10.0f * 2.9f, b.y + 7.0f, 10.0f);
        label(s, tx, b.y + 13.0f, toneTitle(), 12.0f, Color(240, 232, 214), ALIGN_LEFT, tw - 34.0f);
        std::string kind = fTone.gear;
        if (!fTone.format.empty()) kind += (kind.empty() ? "" : " \xC2\xB7 ") + fTone.format;
        if (!kind.empty()) label(s, tx, b.y + 29.0f, kind, 10.0f, Color(200, 182, 148), ALIGN_LEFT, tw);
        if (!fTone.creator.empty()) label(s, tx, b.y + 43.0f, "by " + fTone.creator, 10.0f, Color(214, 206, 190), ALIGN_LEFT, tw);
        if (fToneMissing)
            label(s, tx, b.y + 59.0f, "Not on this computer: click to get it", 9.5f, Color(240, 170, 140), ALIGN_LEFT, tw);
        else {
            const std::string name = modelName();
            label(s, tx, b.y + 59.0f, (name.empty() ? std::string("IR") : name) + "   \xE2\x80\xBA details", 9.5f,
                  Color(180, 172, 158), ALIGN_LEFT, tw);
        }
    }

    void scrim(float s)
    {
        beginPath();
        rect(0, 0, kFaceW * s, kFaceH * s);
        fillColor(Color(0, 0, 0, 0.62f));
        fill();
    }

    // the welcome window, shown before the first sign-in (TONE3000's partnership screen)
    void drawSplash(float s)
    {
        scrim(s);
        const Box b = { kSplashX, kSplashY, kSplashW, kSplashH };
        panel(s, b, 8.0f, 0.97f);
        closeCross(s, kSplashClose);
        const float cx = b.x + b.w / 2, rowY = b.y + 44.0f;
        label(s, cx - 14.0f, rowY, "BASS PRISM PRO", 17.0f, Color(232, 222, 200), ALIGN_RIGHT, 180.0f);
        label(s, cx, rowY, "\xC3\x97", 15.0f, Color(200, 182, 148), ALIGN_CENTER, 20.0f);
        drawLogo(s, cx + 14.0f, rowY - 10.0f, 20.0f, 0, 170.0f);
        fontFaceId(fFont);
        fontSize(12.5f * s);
        textLetterSpacing(0.2f * s);
        textLineHeight(1.3f);
        textAlign(ALIGN_CENTER | ALIGN_TOP);
        fillColor(Color(226, 218, 200));
        textBox((b.x + 32.0f) * s, (b.y + 78.0f) * s, (b.w - 64.0f) * s,
                "Bass Prism Pro has partnered with TONE3000 to give you access to a huge library of "
                "cabinet IRs, shared by players around the world. Sign in on TONE3000, pick a cabinet, "
                "and it loads straight into the pedal.", nullptr);
        button(s, kSplashGo, "CONTINUE", true);
        label(s, cx, kSplashLink.y + kSplashLink.h / 2, "Powered by TONE3000  \xC2\xB7  tone3000.com", 10.0f,
              Color(200, 182, 148, 0.85f), ALIGN_CENTER, kSplashLink.w);
    }

    // the tone details window: picture, name, kind, creator, licence, description, and the MODEL list to switch IRs
    void drawInfo(float s)
    {
        scrim(s);
        const Box b = { kInfoX, kInfoY, kInfoW, kInfoH };
        panel(s, b, 8.0f, 0.97f);
        closeCross(s, kInfoClose);
        drawLogo(s, b.x + 18.0f, b.y + 14.0f, 18.0f, 0, 160.0f);
        tonePicture(s, kInfoImage);

        const float x = kInfoColX, w = kInfoColW;
        label(s, x, b.y + 58.0f, toneTitle(), 17.0f, Color(240, 232, 214), ALIGN_LEFT, w);
        std::string kind = fTone.gear;
        if (!fTone.format.empty()) kind += (kind.empty() ? "" : " \xC2\xB7 ") + fTone.format;
        label(s, x, b.y + 80.0f, kind, 11.5f, Color(200, 182, 148), ALIGN_LEFT, w);
        if (!fTone.creator.empty()) label(s, x, b.y + 97.0f, "by " + fTone.creator, 11.5f, Color(226, 218, 200), ALIGN_LEFT, w);
        if (!fTone.license.empty()) label(s, x, b.y + 113.0f, "Licence: " + T3K::formatLabel(fTone.license), 10.0f, Color(180, 172, 158), ALIGN_LEFT, w);
        if (!fTone.description.empty()) {
            save();
            scissor(x * s, (b.y + 124.0f) * s, w * s, 36.0f * s);
            fontFaceId(fFont);
            fontSize(10.5f * s);
            textLetterSpacing(0.1f * s);
            textLineHeight(1.2f);
            textAlign(ALIGN_LEFT | ALIGN_TOP);
            fillColor(Color(200, 194, 182));
            textBox(x * s, (b.y + 124.0f) * s, w * s, fTone.description.c_str(), nullptr);
            restore();
        }

        // MODEL: every IR of this tone; click one to load it
        label(s, x, kInfoList.y - 9.0f, "MODEL", 10.0f, Color(200, 182, 148), ALIGN_LEFT, 80.0f);
        const Box& l = kInfoList;
        beginPath();
        rect(l.x * s, l.y * s, l.w * s, l.h * s);
        fillColor(Color(8, 8, 9, 0.9f));
        fill();
        strokeColor(Color(200, 182, 148, 0.3f));
        strokeWidth(1.0f * s);
        stroke();
        if (fTone.models.empty())
            label(s, l.x + 8.0f, l.y + kRowH / 2, "Click the block on the pedal to get this IR", 10.5f, Color(180, 172, 158), ALIGN_LEFT, l.w - 16.0f);
        for (int r = 0; r < 7; ++r) {
            const int i = fListTop + r;
            if (i >= (int)fTone.models.size()) break;
            const bool cur = fTone.models[(size_t)i].first == fToneModel;
            const float ry = l.y + r * kRowH;
            if (cur) {
                beginPath();
                rect((l.x + 1.0f) * s, (ry + 1.0f) * s, (l.w - 2.0f) * s, (kRowH - 2.0f) * s);
                fillColor(Color(200, 182, 148, 0.25f));
                fill();
            }
            const std::string& name = fTone.models[(size_t)i].second;
            label(s, l.x + 8.0f, ry + kRowH / 2 + 0.5f, name.empty() ? std::string("IR ") + std::to_string(i + 1) : name, 11.0f,
                  cur ? Color(250, 242, 224) : Color(214, 206, 190), ALIGN_LEFT, l.w - 16.0f);
        }
        if ((int)fTone.models.size() > 7)
            label(s, l.x + l.w, l.y + l.h + 8.0f, std::to_string(fTone.models.size()) + " IRs: scroll for more", 9.0f,
                  Color(180, 172, 158), ALIGN_RIGHT, l.w);

        // what the link is doing (a new IR on its way, or a problem)
        const T3K::Link::Phase ph = fT3k.phase();
        if (ph != T3K::Link::kIdle && !fT3k.message().empty())
            label(s, b.x + 18.0f, kInfoView.y - 14.0f, fT3k.message(), 10.5f,
                  ph == T3K::Link::kFailed ? Color(240, 170, 140) : Color(226, 218, 200), ALIGN_LEFT, b.w - 36.0f);

        button(s, kInfoView, "VIEW ON TONE3000", false);
        button(s, kInfoBrowse, "BROWSE TONE3000", false);
        if (T3K::signedIn()) button(s, kInfoSignOut, "SIGN OUT", false);
    }

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BassPrismProUI)
};

UI* createUI()
{
    return new BassPrismProUI();
}

END_NAMESPACE_DISTRHO

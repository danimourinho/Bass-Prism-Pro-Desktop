// Bass Prism Pro pedal face for the desktop plugin.
// It draws the same pictures as the MOD pedal face, and only moves the plugin's controls:
// it never touches the sound engine.
#include "DistrhoUI.hpp"
#include "BassPrismProArt.hpp"
#include "BassPrismPath.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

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
        loadCab(filename);
    }

    void onNanoDisplay() override
    {
        const float s = scale();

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

        // the control under the mouse (or being moved) shows its value in a small box under it
        if (fEdit >= 0) drawValueBox(s, (uint32_t)fEdit, true);
        else if (fDrag >= 0) drawValueBox(s, (uint32_t)fDrag, false);
        else if (fHover >= 0) drawValueBox(s, (uint32_t)fHover, false);
    }

    bool onMouse(const MouseEvent& ev) override
    {
        const float s = scale();
        const float mx = ev.pos.getX() / s, my = ev.pos.getY() / s;
        const bool onIr = onIrButton(mx, my);
        // right-click on CAB IR SELECT (or on the file name): take the cabinet file out
        if (ev.button == kMouseButtonRight && ev.press && onIr) { loadCab(""); return true; }
        if (ev.button != 1) return false;

        if (!ev.press) {
            if (fIrDown) {   // IR button released: open the file window
                fIrDown = false;
                repaint();
                if (onIr) browseCab();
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
        if (slash != std::string::npos) { dir = fCabPath.substr(0, slash + 1); opts.startDir = dir.c_str(); }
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

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BassPrismProUI)
};

UI* createUI()
{
    return new BassPrismProUI();
}

END_NAMESPACE_DISTRHO

// Views for the chord, bass and loop sections, and the mixer strip
struct ChordView : Component, Timer
{
    Arp& a; TextButton mode[5]; ComboBox filter; Slider knob[7];
    std::atomic<int>* value[7];
    ChordView(Arp& p) : a(p), value { &p.desk.cfCut, &p.desk.cfRes, &p.desk.flange, &p.desk.flRate, &p.desk.chorus, &p.desk.phaser, &p.desk.duck }
    {
        const char* n[] = { "Pad", "Strum: quarters", "Strum: eighths", "Strum: pop", "Off" };
        for (int i = 0; i < 5; ++i)
        {
            mode[i].setButtonText(n[i]); addAndMakeVisible(mode[i]);
            mode[i].onClick = [this, i] { a.chordMode = i; };
        }
        filter.addItemList({ "Filter off", "Low pass", "High pass" }, 1); addAndMakeVisible(filter);
        filter.onChange = [this] { a.desk.cfType = filter.getSelectedItemIndex(); };
        for (int i = 0; i < 7; ++i)
        {
            knob[i].setSliderStyle(Slider::RotaryHorizontalVerticalDrag); knob[i].setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
            knob[i].setRange(0, 100, 1); addAndMakeVisible(knob[i]);
            knob[i].getProperties().set("led", (int64) partHue[P_CHORD]);
            knob[i].onValueChange = [this, i] { value[i]->store((int) knob[i].getValue()); };
        }
        startTimerHz(10);
    }
    void timerCallback() override
    {
        if (!isVisible()) return;
        for (int i = 0; i < 5; ++i) mode[i].setToggleState(a.chordMode.load() == i, dontSendNotification);
        filter.setSelectedItemIndex(a.desk.cfType.load(), dontSendNotification);
        for (int i = 0; i < 7; ++i) if (!knob[i].isMouseButtonDown()) knob[i].setValue(value[i]->load(), dontSendNotification);
        repaint();
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced(20).removeFromTop(36);
        for (auto& b : mode) b.setBounds(r.removeFromLeft(150).reduced(4, 0));
        auto fx = getLocalBounds().reduced(20).removeFromBottom(86);
        filter.setBounds(fx.removeFromLeft(150).withSizeKeepingCentre(140, 32));
        const int w = fx.getWidth() / 7;
        for (auto& k : knob) k.setBounds(fx.removeFromLeft(w).withTrimmedTop(16));
    }
    void paint(Graphics& g) override
    {
        g.fillAll(panel);
        const int id = a.shownChord.load() - 1;
        g.setColour(Colour(partHue[P_CHORD])); g.setFont(displayFont(52.0f));
        g.drawText(id < 0 ? String("-") : roots[id / 6] + quals[id % 6], getLocalBounds().withTrimmedTop(60).withTrimmedBottom(130), Justification::centred);
        g.setFont(uiFont(11.0f, true)); g.setColour(dim);
        const char* names[] = { "CUTOFF", "RESONANCE", "FLANGER", "RATE", "CHORUS", "PHASER", "SIDECHAIN" };
        for (int i = 0; i < 7; ++i) g.drawText(names[i], knob[i].getX(), knob[i].getY() - 16, knob[i].getWidth(), 14, Justification::centred);
    }
};

struct BassView : Component, Timer
{
    Arp& a; TextButton follow { "Follow chord" }, lane { "Velocity" };
    ComboBox style, slide; Slider vol, pan;
    static constexpr int TOP = 34, LEFT = 46, NROWS = 24, LANE = 74;
    int from = -1, row = 0, selected = -1;
    bool erase = false, inLane = false, panLane = false;
    BassView(Arp& p) : a(p)
    {
        for (Component* c : std::initializer_list<Component*> { &follow, &lane, &style, &slide, &vol, &pan }) addAndMakeVisible(c);
        follow.onClick = [this] { a.bassFollow = !a.bassFollow.load(); };
        lane.onClick = [this] { panLane = !panLane; lane.setButtonText(panLane ? "Pan" : "Velocity"); repaint(); };
        style.addItemList({ "Fingers: alternate", "Middle finger", "Index finger", "Ghost note", "Harmonic", "Percussive right hand",
                            "Tapping", "Slap", "Pop", "Ghost slap", "Percussive left hand" }, 1);
        slide.addItemList({ "No slide", "Slide", "Smooth slide (legato)", "Slide in", "Slide out", "Grace note up", "Grace note down" }, 1);
        style.setSelectedItemIndex(0, dontSendNotification); slide.setSelectedItemIndex(0, dontSendNotification);
        style.onChange = [this] { if (selected >= 0) a.bart[selected] = style.getSelectedItemIndex(); };
        slide.onChange = [this] { if (selected >= 0) a.bslide[selected] = slide.getSelectedItemIndex(); };
        for (auto* s : { &vol, &pan })
        {
            s->setSliderStyle(Slider::LinearHorizontal); s->setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
            s->setColour(Slider::thumbColourId, Colour(partHue[P_BASS]));
        }
        vol.setRange(0, 100, 1); pan.setRange(-100, 100, 1); vol.setDoubleClickReturnValue(true, 80); pan.setDoubleClickReturnValue(true, 0);
        vol.onValueChange = [this] { a.pVol[P_BASS] = (int) vol.getValue(); };
        pan.onValueChange = [this] { a.desk.knob[P_BASS][K_PAN] = (int) pan.getValue(); };
        startTimerHz(30);
    }
    void timerCallback() override
    {
        if (!isVisible()) return;
        follow.setToggleState(a.bassFollow.load(), dontSendNotification);
        if (!vol.isMouseButtonDown()) vol.setValue(a.pVol[P_BASS].load(), dontSendNotification);
        if (!pan.isMouseButtonDown()) pan.setValue(a.desk.knob[P_BASS][K_PAN].load(), dontSendNotification);
        repaint();
    }
    void resized() override
    {
        auto r = getLocalBounds().removeFromTop(TOP).reduced(4, 4);
        follow.setBounds(r.removeFromLeft(110)); r.removeFromLeft(10);
        style.setBounds(r.removeFromLeft(200)); r.removeFromLeft(8);
        slide.setBounds(r.removeFromLeft(200)); r.removeFromLeft(10);
        lane.setBounds(r.removeFromLeft(90)); r.removeFromLeft(40);
        const int w = jmax(60, (r.getWidth() - 46) / 2);
        vol.setBounds(r.removeFromLeft(w)); r.removeFromLeft(46);
        pan.setBounds(r.removeFromLeft(w));
    }
    float cw() const { return (getWidth() - LEFT) / (float) a.get("length"); }
    float ch() const { return (getHeight() - TOP - LANE) / (float) NROWS; }
    void paint(Graphics& g) override
    {
        g.fillAll(bg);
        const int n = a.get("length"), now = a.playStep.load(), bottom = getHeight() - LANE;
        const Colour hue(partHue[P_BASS]);
        g.setColour(dim); g.setFont(uiFont(10.0f, true));
        g.drawText("VOL", vol.getX() - 34, vol.getY(), 32, vol.getHeight(), Justification::centredRight);
        g.drawText("PAN", pan.getX() - 34, pan.getY(), 32, pan.getHeight(), Justification::centredRight);
        for (int r = 0; r < NROWS; ++r)
        {
            const float y = TOP + (NROWS - 1 - r) * ch();
            g.setColour(String("010100101010")[r % 12] == '1' ? panel.darker(0.5f) : panel);
            g.fillRect((float) LEFT, y, (float) (getWidth() - LEFT), ch() - 1);
            g.setColour(text); g.setFont(uiFont(10.0f));
            g.drawText(roots[r % 12] + String(1 + r / 12), 0, (int) y, LEFT - 6, (int) ch(), Justification::centredRight);
        }
        g.setColour(panel); g.fillRect(LEFT, bottom + 4, getWidth() - LEFT, LANE - 4);
        g.setColour(dim); g.setFont(uiFont(10.0f, true)); g.drawText(panLane ? "PAN" : "VEL", 0, bottom, LEFT - 6, LANE, Justification::centredRight);
        const char* mark[] = { "", "M", "I", "GH", "HA", "PR", "TAP", "SL", "POP", "GS", "PL" };
        const char* arrow[] = { "", " /", " ~", " <", " >", " +", " -" };
        for (int s = 0; s < n; ++s)
        {
            const float x = LEFT + s * cw();
            if (s == now) { g.setColour(hue.withAlpha(0.18f)); g.fillRect(x, (float) TOP, cw(), (float) (getHeight() - TOP)); }
            g.setColour(line); g.fillRect(x, (float) TOP, 1.0f, (float) (getHeight() - TOP));
            const int b = a.bass[s].load();
            if (b <= 0) continue;
            const bool tied = a.btie[s].load() != 0;
            const Rectangle<float> note(x + (tied ? -2 : 2), TOP + (NROWS - b) * ch() + 1, cw() - (tied ? 0 : 4), ch() - 3);
            g.setColour(hue.withMultipliedBrightness(0.5f + 0.5f * a.bvel[s].load() / 127.0f)); g.fillRoundedRectangle(note, 2.0f);
            if (tied) continue;
            if (s == selected) { g.setColour(Colours::white); g.drawRoundedRectangle(note, 2.0f, 1.5f); }
            g.setColour(Colours::black); g.setFont(uiFont(9.0f, true));
            g.drawText(String(mark[jlimit(0, 10, a.bart[s].load())]) + arrow[jlimit(0, 6, a.bslide[s].load())], note.toNearestInt().reduced(2, 0), Justification::centredLeft);
            g.setColour(hue);
            if (panLane)
            {
                const float mid = bottom + 4 + (LANE - 4) * 0.5f, off = (a.bpan[s].load() - 64) / 64.0f * (LANE - 10) * 0.5f;
                g.fillRect(x + 3, jmin(mid, mid - off), 5.0f, jmax(2.0f, std::abs(off)));
            }
            else
            {
                const float h = a.bvel[s].load() / 127.0f * (LANE - 8);
                g.fillRect(x + 3, getHeight() - h, 5.0f, h);
            }
        }
    }
    int stepAt(int x) const { return jlimit(0, a.get("length") - 1, (int) ((x - LEFT) / cw())); }
    int startOf(int s) const { while (s > 0 && a.btie[s].load()) --s; return s; }
    void setLane(const MouseEvent& e)
    {
        const int s = startOf(stepAt(e.x));
        if (a.bass[s].load() == 0) return;
        const float v = jlimit(0.0f, 1.0f, (getHeight() - e.y) / (float) (LANE - 8));
        if (panLane) a.bpan[s] = roundToInt(v * 127); else a.bvel[s] = jmax(1, roundToInt(v * 127));
        repaint();
    }
    void mouseDown(const MouseEvent& e) override
    {
        from = -1; inLane = e.y >= getHeight() - LANE;
        if (e.x < LEFT || e.y < TOP) return;
        if (inLane) { setLane(e); return; }
        const int s = stepAt(e.x);
        row = jlimit(0, NROWS - 1, NROWS - 1 - (int) ((e.y - TOP) / ch()));
        const bool hit = a.bass[s].load() == row + 1;
        erase = hit && (e.mods.isPopupMenu() || e.getNumberOfClicks() > 1);
        if (hit && !erase)   // select: the two menus show and edit this note
        {
            selected = startOf(s);
            style.setSelectedItemIndex(a.bart[selected].load(), dontSendNotification);
            slide.setSelectedItemIndex(a.bslide[selected].load(), dontSendNotification);
            return;
        }
        if (!erase && e.mods.isPopupMenu()) return;
        from = s; put(s);
    }
    void mouseDrag(const MouseEvent& e) override   // drag to the right = long note
    {
        if (inLane) { if (e.x >= LEFT) setLane(e); return; }
        if (from >= 0) for (int s = from; s <= stepAt(e.x); ++s) put(s);
    }
    void put(int s)
    {
        if (erase) { if (a.bass[s].load() == row + 1) { a.bass[s] = 0; a.btie[s] = 0; if (s + 1 < STEPS) a.btie[s + 1] = 0; if (selected == s) selected = -1; } return; }
        a.bass[s] = row + 1; a.btie[s] = s > from ? 1 : 0;
        if (s + 1 < STEPS) a.btie[s + 1] = 0;
        if (s == from) { a.bart[s] = style.getSelectedItemIndex(); a.bslide[s] = slide.getSelectedItemIndex(); a.bvel[s] = 100; a.bpan[s] = 64; selected = s; }
    }
};

struct LoopView : Component, Timer
{
    Arp& a; TextButton load { "Import WAV / MP3" }, remove { "Remove" }; ComboBox beats;
    std::unique_ptr<FileChooser> chooser;
    String error;
    LoopView(Arp& p) : a(p)
    {
        addAndMakeVisible(load); addAndMakeVisible(remove); addAndMakeVisible(beats);
        for (int n : { 1, 2, 4, 8, 12, 16, 24, 32, 48, 64, 128 }) beats.addItem(String(n) + " beats", n);
        beats.onChange = [this] { if (beats.getSelectedId() > 0) a.curLoop().beats = beats.getSelectedId(); };
        remove.onClick = [this] { a.curLoop().clear(); repaint(); };
        load.onClick = [this]
        {
            chooser = std::make_unique<FileChooser>("Import loop", File(), "*.wav;*.mp3");
            chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this](const FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (f == File()) return;
                error = a.curLoop().load(f) ? String() : String("Could not read this file (WAV or MP3, up to 2 minutes).");
                repaint();
            });
        };
        startTimerHz(10);
    }
    void timerCallback() override
    {
        if (!isVisible()) return;
        const int n = a.curLoop().beats.load();
        if (beats.indexOfItemId(n) < 0) beats.addItem(String(n) + " beats", n);
        beats.setSelectedId(n, dontSendNotification);
        repaint();
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced(16).removeFromTop(32);
        load.setBounds(r.removeFromLeft(170)); r.removeFromLeft(8);
        remove.setBounds(r.removeFromLeft(90)); r.removeFromLeft(8);
        beats.setBounds(r.removeFromLeft(130));
    }
    void paint(Graphics& g) override
    {
        g.fillAll(panel);
        auto area = getLocalBounds().reduced(16).withTrimmedTop(70);
        g.setColour(text); g.setFont(uiFont(13.0f));
        auto& loop = a.curLoop();
        const char* scenes[] = { "INTRO", "VAR 1", "VAR 2", "VAR 3", "VAR 4", "FILL 1", "FILL 2", "FILL 3", "FILL 4", "ENDING" };
        g.drawText("Loop of " + String(scenes[a.scene.load()]) + "  -  drag a WAV or MP3 file here",
                   getLocalBounds().reduced(16).withTrimmedTop(40).withHeight(22), Justification::centredLeft);
        const auto& b = loop.source;
        if (error.isNotEmpty() || b.getNumSamples() == 0)
        {
            g.drawText(error.isNotEmpty() ? error : loop.path.isNotEmpty() ? "File not found: " + loop.path : String("No loop loaded"),
                       area, Justification::centred);
            return;
        }
        const double original = loop.beats.load() * 60.0 * loop.sourceRate / b.getNumSamples();
        g.drawText(File(loop.path).getFileName() + "   |   loop " + String(original, 1) + " BPM  ->  project "
                   + String(a.bpmNow.load(), 1) + " BPM", area.removeFromTop(24), Justification::centredLeft);
        g.setColour(noteCol);
        const int w = area.getWidth(), per = jmax(1, b.getNumSamples() / jmax(1, w));
        for (int x = 0; x < w && x * per < b.getNumSamples(); ++x)
        {
            const float m = jmin(1.0f, b.getMagnitude(x * per, jmin(per, b.getNumSamples() - x * per)));
            g.fillRect((float) (area.getX() + x), area.getCentreY() - m * area.getHeight() * 0.45f, 1.0f, jmax(1.0f, m * area.getHeight() * 0.9f));
        }
    }
};

struct Mixer : Component, Timer
{
    Arp& a;
    TextButton name[PARTS], m[PARTS], s[PARTS], syn[PARTS];
    Slider vol[PARTS];
    std::function<void(int)> onSelect;
    Mixer(Arp& p) : a(p)
    {
        for (int i = 0; i < PARTS; ++i)
        {
            name[i].setButtonText(partName[i]); m[i].setButtonText("M"); s[i].setButtonText("S"); syn[i].setButtonText("SYN");
            for (auto* b : { &name[i], &m[i], &s[i], &syn[i] }) addAndMakeVisible(b);
            syn[i].setVisible(i != P_LOOP);
            syn[i].setTooltip("On: built-in sound. Off: hosted instrument / MIDI out.");
            name[i].onClick = [this, i] { if (onSelect) onSelect(i); };
            m[i].onClick = [this, i] { a.pMute[i] = !a.pMute[i].load(); };
            s[i].onClick = [this, i] { a.pSolo[i] = !a.pSolo[i].load(); };
            syn[i].onClick = [this, i] { a.pSynth[i] = !a.pSynth[i].load(); };
            vol[i].setSliderStyle(Slider::LinearHorizontal); vol[i].setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
            vol[i].setRange(0, 100, 1); addAndMakeVisible(vol[i]);
            vol[i].onValueChange = [this, i] { a.pVol[i] = (int) vol[i].getValue(); };
        }
        startTimerHz(10); timerCallback();
    }
    void timerCallback() override
    {
        for (int i = 0; i < PARTS; ++i)
        {
            name[i].setToggleState(a.get("section") == i, dontSendNotification);
            m[i].setToggleState(a.pMute[i].load(), dontSendNotification);
            s[i].setToggleState(a.pSolo[i].load(), dontSendNotification);
            syn[i].setToggleState(a.pSynth[i].load(), dontSendNotification);
            if (!vol[i].isMouseButtonDown()) vol[i].setValue(a.pVol[i].load(), dontSendNotification);
        }
    }
    void resized() override
    {
        const int w = getWidth() / PARTS;
        for (int i = 0; i < PARTS; ++i)
        {
            Rectangle<int> c(i * w, 0, w - 6, getHeight());
            auto top = c.removeFromTop(30);
            syn[i].setBounds(top.removeFromRight(40)); s[i].setBounds(top.removeFromRight(28)); m[i].setBounds(top.removeFromRight(28));
            name[i].setBounds(top);
            vol[i].setBounds(c);
        }
    }
};

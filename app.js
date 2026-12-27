// ============================================================
// JARVIS Main Live Chat App
// ============================================================
(() => {
  const $ = (id) => document.getElementById(id);

  let settings = window.JarvisStorage.loadSettings();
  let habits   = window.JarvisStorage.loadHabits();
  let chats    = window.JarvisStorage.loadChats();
  let recognition = null;
  let isListening = false;

  // ---------- Lock Screen ----------
  function unlock() {
    $("lockScreen").classList.add("hidden");
    $("app").classList.remove("hidden");
    renderChats();
    updateStatusDot();
    $("msgInput").focus();
  }

  function lock() {
    $("app").classList.add("hidden");
    $("drawerBackdrop").classList.add("hidden");
    $("lockScreen").classList.remove("hidden");
    $("pinInput").value = "";
    $("lockError").textContent = "";
    $("pinInput").focus();
  }

  $("lockForm").addEventListener("submit", (e) => {
    e.preventDefault();
    const entered = $("pinInput").value.trim();
    const expected = (settings.appPassword || "2512").trim();
    if (entered === expected) {
      sessionStorage.setItem("jarvis_unlocked", "1");
      unlock();
    } else {
      $("lockError").textContent = "ખોટો પાસવર્ડ. ફરી પ્રયત્ન કરો.";
      $("pinInput").select();
    }
  });

  $("lockBtn").addEventListener("click", () => {
    sessionStorage.removeItem("jarvis_unlocked");
    lock();
  });

  // ---------- Status & UI Helpers ----------
  function updateStatusDot() {
    const keyReady = settings.geminiApiKey && !settings.geminiApiKey.includes("YOUR_GEMINI_API_KEY");
    $("statusDot").classList.toggle("online", !!keyReady);
  }

  function appendMessage(role, text, metaText = "") {
    const welcome = $("welcomeBox");
    if (welcome) welcome.remove();

    const div = document.createElement("div");
    div.className = "msg " + (role === "user" ? "user" : "bot");
    div.textContent = text;

    if (metaText) {
      const meta = document.createElement("span");
      meta.className = "msg-meta";
      meta.textContent = metaText;
      div.appendChild(meta);
    }

    $("chat").appendChild(div);
    $("chatWrap").scrollTop = $("chatWrap").scrollHeight;
    return div;
  }

  function renderChats() {
    if (chats.length === 0) return;
    const welcome = $("welcomeBox");
    if (welcome) welcome.remove();
    $("chat").innerHTML = "";
    for (const c of chats) {
      appendMessage(c.role, c.text, c.meta || "");
    }
  }

  function speakText(text) {
    if (!("speechSynthesis" in window) || !text) return;
    const utt = new SpeechSynthesisUtterance(text.slice(0, 600));
    utt.lang = /[઀-૿]/.test(text) ? "gu-IN" : "en-US";
    window.speechSynthesis.cancel();
    window.speechSynthesis.speak(utt);
  }

  function buildSystemInstruction() {
    const p = settings.userProfile || {};
    const goals = (p.goals || []).map(g => `- ${g}`).join("\n");
    const prefs = (p.preferences || []).map(x => `- ${x}`).join("\n");
    const saved = habits.map(h => `- ${h}`).join("\n");

    return `You are JARVIS, a calm, smart, personal AI assistant for ${p.name || "Boss"} (Location: ${p.location || "Gujarat, India"}).
Preferred language: ${p.preferredLanguage || "Gujarati"} (respond naturally in Gujarati or Romanized Gujarati if the user writes that way).
Style: ${p.style || "Simple, calm, direct, concise, no clutter"}.

User goals:
${goals}

Preferences:
${prefs}

${saved ? "Saved personal habits:\n" + saved : ""}

Note: Sensitive tokens like [PHONE_1], [EMAIL_1], [API_KEY_1], or [SECRET_1] are protected by the user's local privacy filter. Keep them untouched if referencing them.`;
  }

  // ---------- Send Message with Dual Filters ----------
  async function handleSend() {
    const rawText = $("msgInput").value.trim();
    if (!rawText) return;
    $("msgInput").value = "";

    // Show user's original message locally
    appendMessage("user", rawText);
    chats.push({ role: "user", text: rawText });
    window.JarvisStorage.saveChats(chats);

    const apiKey = (settings.geminiApiKey || "").trim();
    if (!apiKey || apiKey.includes("YOUR_GEMINI_API_KEY")) {
      const msg = "Gemini API Key હજી સેટ નથી. ઉપરના ⚙️ Settings માં તમારી API Key સેવ કરો.";
      appendMessage("bot", msg);
      return;
    }

    // FILTER 1: Outgoing Privacy Filter (blocks personal details from going to Gemini)
    const f1 = window.JarvisFilters.applyOutgoingPrivacyFilter(
      rawText,
      settings.filters.outgoingPrivacyFilter
    );

    const thinkingEl = appendMessage("bot", "વિચારી રહ્યો છું...");

    try {
      const url = `https://generativelanguage.googleapis.com/v1beta/models/${encodeURIComponent(settings.geminiModel || "gemini-2.5-flash")}:generateContent?key=${encodeURIComponent(apiKey)}`;

      const recent = chats.slice(-10).map((c, idx, arr) => ({
        role: c.role === "user" ? "user" : "model",
        parts: [{ text: (idx === arr.length - 1 && c.role === "user") ? f1.cleanText : c.text }]
      }));

      const res = await fetch(url, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          system_instruction: { parts: [{ text: buildSystemInstruction() }] },
          contents: recent
        })
      });

      const data = await res.json();
      if (!res.ok) {
        throw new Error(data?.error?.message || "API Error");
      }

      const rawReply = data?.candidates?.[0]?.content?.parts?.[0]?.text || "જવાબ મળ્યો નથી.";

      // FILTER 2: Incoming Personalization Filter (adapts answer to user's brain & restores local tokens)
      const f2 = window.JarvisFilters.applyIncomingPersonalizationFilter(
        rawReply,
        f1.map,
        settings.userProfile,
        habits,
        settings.filters.incomingPersonalizeFilter
      );

      const metaParts = [];
      if (f1.maskedItems.length > 0) {
        metaParts.push(`Filter 1 protected: ${f1.maskedItems.join(", ")}`);
      }
      if (f2.personalized) {
        metaParts.push("Filter 2 personalized");
      }
      const metaText = metaParts.join(" • ");

      thinkingEl.remove();
      appendMessage("bot", f2.finalReply, metaText);
      speakText(f2.finalReply);

      chats.push({ role: "bot", text: f2.finalReply, meta: metaText });
      window.JarvisStorage.saveChats(chats);

      // Sync scrubbed prompt (never raw personal data!) to Supabase if configured
      window.JarvisStorage.syncChatToSupabase(settings, "user", f1.cleanText);
      window.JarvisStorage.syncChatToSupabase(settings, "bot", f2.finalReply);

    } catch (err) {
      thinkingEl.textContent = "⚠️ એરર: " + err.message;
    }
  }

  $("sendBtn").addEventListener("click", handleSend);
  $("msgInput").addEventListener("keydown", (e) => {
    if (e.key === "Enter") handleSend();
  });

  // ---------- Voice Input ----------
  $("micBtn").addEventListener("click", () => {
    const SR = window.SpeechRecognition || window.webkitSpeechRecognition;
    if (!SR) {
      alert("આ બ્રાઉઝરમાં Voice સપોર્ટ નથી. Chrome અથવા Edge વાપરો.");
      return;
    }
    if (!recognition) {
      recognition = new SR();
      recognition.lang = settings.userProfile.preferredLanguage === "English" ? "en-US" : "gu-IN";
      recognition.interimResults = false;
      recognition.onresult = (e) => {
        $("msgInput").value = e.results[0][0].transcript;
        handleSend();
      };
      recognition.onend = () => {
        isListening = false;
        $("micBtn").classList.remove("listening");
      };
    }
    if (isListening) {
      recognition.stop();
    } else {
      isListening = true;
      $("micBtn").classList.add("listening");
      recognition.start();
    }
  });

  // ---------- Settings Drawer ----------
  function openDrawer() {
    $("cfgGeminiKey").value = settings.geminiApiKey.includes("YOUR_GEMINI_API_KEY") ? "" : settings.geminiApiKey;
    $("cfgModel").value     = settings.geminiModel || "gemini-2.5-flash";
    $("cfgSupaUrl").value   = settings.supabaseUrl.includes("YOUR_SUPABASE_PROJECT_URL") ? "" : settings.supabaseUrl;
    $("cfgSupaKey").value   = settings.supabasePublishableKey || "";
    $("cfgFilter1").checked = !!settings.filters.outgoingPrivacyFilter;
    $("cfgFilter2").checked = !!settings.filters.incomingPersonalizeFilter;
    $("cfgName").value      = settings.userProfile.name || "Boss";
    $("cfgLang").value      = settings.userProfile.preferredLanguage || "Gujarati";
    $("cfgPassword").value  = settings.appPassword || "2512";

    $("supaStatus").textContent = window.JarvisStorage.isSupabaseReady(settings)
      ? "✅ Supabase Sync Ready"
      : "Project URL ઉમેરશો એટલે Supabase sync ચાલુ થશે (અત્યારે local save ચાલુ છે).";
    $("habitCount").textContent = `Saved habits: ${habits.length}`;

    $("drawerBackdrop").classList.remove("hidden");
  }

  $("settingsBtn").addEventListener("click", openDrawer);
  $("closeDrawerBtn").addEventListener("click", () => $("drawerBackdrop").classList.add("hidden"));
  $("drawerBackdrop").addEventListener("click", (e) => {
    if (e.target === $("drawerBackdrop")) $("drawerBackdrop").classList.add("hidden");
  });

  $("saveSettingsBtn").addEventListener("click", () => {
    const newKey = $("cfgGeminiKey").value.trim();
    if (newKey) settings.geminiApiKey = newKey;
    settings.geminiModel = $("cfgModel").value.trim() || "gemini-2.5-flash";

    const newUrl = $("cfgSupaUrl").value.trim();
    settings.supabaseUrl = newUrl || "YOUR_SUPABASE_PROJECT_URL";
    settings.supabasePublishableKey = $("cfgSupaKey").value.trim() || settings.supabasePublishableKey;

    settings.filters.outgoingPrivacyFilter     = $("cfgFilter1").checked;
    settings.filters.incomingPersonalizeFilter = $("cfgFilter2").checked;
    settings.userProfile.name                  = $("cfgName").value.trim() || "Boss";
    settings.userProfile.preferredLanguage     = $("cfgLang").value;
    settings.appPassword                       = $("cfgPassword").value.trim() || "2512";

    window.JarvisStorage.saveSettings(settings);
    updateStatusDot();
    $("drawerBackdrop").classList.add("hidden");
    appendMessage("bot", "✅ બધી સેટિંગ્સ સેવ થઈ ગઈ છે.");
  });

  $("addHabitBtn").addEventListener("click", async () => {
    const h = $("newHabitInput").value.trim();
    if (!h) return;
    habits.push(h);
    window.JarvisStorage.saveHabits(habits);
    await window.JarvisStorage.syncHabitToSupabase(settings, h);
    $("newHabitInput").value = "";
    $("habitCount").textContent = `Saved habits: ${habits.length}`;
  });

  $("clearChatBtn").addEventListener("click", () => {
    chats = [];
    window.JarvisStorage.saveChats(chats);
    $("chat").innerHTML = `<div class="welcome" id="welcomeBox"><h2>ચેટ સાફ થઈ ગઈ</h2><p>નવી વાતચીત શરૂ કરો.</p></div>`;
    $("drawerBackdrop").classList.add("hidden");
  });

  // ---------- Bluetooth ----------
  $("btConnectBtn").addEventListener("click", async () => {
    try {
      const name = await window.JarvisBluetooth.connect();
      $("btStatus").textContent = `✅ Connected: ${name}`;
    } catch (err) {
      $("btStatus").textContent = `⚠️ ${err.message}`;
    }
  });

  $("btStatusBtn").addEventListener("click", async () => {
    try {
      const ok = await window.JarvisBluetooth.sendCommand("STATUS");
      $("btStatus").textContent = ok ? "✅ STATUS sent" : "Device connected નથી અથવા BLE serial service નથી.";
    } catch (err) {
      $("btStatus").textContent = `⚠️ ${err.message}`;
    }
  });

  // Auto-unlock only within the same active tab session
  if (sessionStorage.getItem("jarvis_unlocked") === "1") {
    unlock();
  }
})();

// ============================================================
// JARVIS Storage — Supabase Sync + LocalStorage Fallback
// ============================================================
window.JarvisStorage = (() => {
  const LS_SETTINGS = "jarvis_settings_v2";
  const LS_HABITS   = "jarvis_habits_v2";
  const LS_CHATS    = "jarvis_chats_v2";

  function loadSettings() {
    const base = structuredClone(window.JARVIS_CONFIG);
    try {
      const saved = JSON.parse(localStorage.getItem(LS_SETTINGS) || "{}");
      return {
        ...base,
        ...saved,
        userProfile: { ...base.userProfile, ...(saved.userProfile || {}) },
        filters:     { ...base.filters,     ...(saved.filters || {}) }
      };
    } catch {
      return base;
    }
  }

  function saveSettings(settings) {
    localStorage.setItem(LS_SETTINGS, JSON.stringify(settings));
  }

  function loadHabits() {
    try {
      return JSON.parse(localStorage.getItem(LS_HABITS) || "[]");
    } catch {
      return [];
    }
  }

  function saveHabits(habits) {
    localStorage.setItem(LS_HABITS, JSON.stringify(habits));
  }

  function loadChats() {
    try {
      return JSON.parse(localStorage.getItem(LS_CHATS) || "[]");
    } catch {
      return [];
    }
  }

  function saveChats(chats) {
    localStorage.setItem(LS_CHATS, JSON.stringify(chats.slice(-40)));
  }

  function isSupabaseReady(settings) {
    const url = (settings.supabaseUrl || "").trim();
    const key = (settings.supabasePublishableKey || "").trim();
    return url.startsWith("https://") && !url.includes("YOUR_SUPABASE_PROJECT_URL") && key.length > 10;
  }

  function headers(settings) {
    return {
      "Content-Type": "application/json",
      "apikey": settings.supabasePublishableKey.trim(),
      "Authorization": `Bearer ${settings.supabasePublishableKey.trim()}`
    };
  }

  async function syncHabitToSupabase(settings, habitText) {
    if (!isSupabaseReady(settings)) return false;
    try {
      const res = await fetch(`${settings.supabaseUrl.replace(/\/$/, "")}/rest/v1/jarvis_memory`, {
        method: "POST",
        headers: { ...headers(settings), "Prefer": "return=minimal" },
        body: JSON.stringify({ content: habitText })
      });
      return res.ok;
    } catch {
      return false;
    }
  }

  async function syncChatToSupabase(settings, role, message) {
    if (!isSupabaseReady(settings)) return false;
    try {
      const res = await fetch(`${settings.supabaseUrl.replace(/\/$/, "")}/rest/v1/jarvis_chats`, {
        method: "POST",
        headers: { ...headers(settings), "Prefer": "return=minimal" },
        body: JSON.stringify({ role, message })
      });
      return res.ok;
    } catch {
      return false;
    }
  }

  return {
    loadSettings,
    saveSettings,
    loadHabits,
    saveHabits,
    loadChats,
    saveChats,
    isSupabaseReady,
    syncHabitToSupabase,
    syncChatToSupabase
  };
})();

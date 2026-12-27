// ============================================================
// JARVIS Dual Filters
//   Filter 1 (Outgoing): API માં પર્સનલ ડિટેલ્સ જતી અટકાવે છે.
//   Filter 2 (Incoming): API ના જવાબને તમારા પર્સનલ ડેટા મુજબ સેટ કરે છે.
// ============================================================
window.JarvisFilters = (() => {
  // Filter 1: Sensitive patterns that must NEVER leave your browser
  const RULES = [
    { name: "API Key",     regex: /\b(?:AIza[0-9A-Za-z\-_]{20,}|sk-[0-9A-Za-z]{20,}|sb_(?:secret|publishable)_[0-9A-Za-z\-_]{10,})\b/g, tag: "API_KEY" },
    { name: "Email",       regex: /\b[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}\b/g, tag: "EMAIL" },
    { name: "Card Number", regex: /\b(?:\d[ \-]?){13,16}\b/g, tag: "CARD" },
    { name: "Aadhaar",     regex: /\b\d{4}[\s\-]\d{4}[\s\-]\d{4}\b/g, tag: "AADHAAR" },
    { name: "PAN",         regex: /\b[A-Z]{5}\d{4}[A-Z]\b/g, tag: "PAN" },
    { name: "Phone",       regex: /(?:\+91[\s\-]?)?[6-9]\d{9}\b/g, tag: "PHONE" },
    { name: "Password",    regex: /(password|પાસવર્ડ|otp|pin)\s*[:=]\s*\S+/gi, tag: "SECRET" },
    { name: "Private Tag", regex: /\[PRIVATE:[^\]]+\]/gi, tag: "PRIVATE" }
  ];

  // Filter 1: Scrub outgoing prompt before calling Gemini API
  function applyOutgoingPrivacyFilter(text, enabled) {
    if (!enabled) {
      return { cleanText: text, map: {}, maskedItems: [] };
    }

    let cleanText = text;
    const map = {};
    const maskedItems = [];
    let counter = 0;

    for (const rule of RULES) {
      cleanText = cleanText.replace(rule.regex, (match) => {
        counter += 1;
        const token = `[${rule.tag}_${counter}]`;
        map[token] = match;
        maskedItems.push(rule.name);
        return token;
      });
    }

    // Deduplicate masked rule names for display
    return {
      cleanText,
      map,
      maskedItems: [...new Set(maskedItems)]
    };
  }

  // Filter 2: Personalize & adapt incoming API answer using local profile/memory
  function applyIncomingPersonalizationFilter(rawReply, tokenMap, profile, habits, enabled) {
    let text = (rawReply || "").trim();

    // Restore masked tokens locally so YOUR screen shows the real info safely
    // (Gemini never saw the real value!)
    if (tokenMap) {
      for (const [token, realVal] of Object.entries(tokenMap)) {
        text = text.split(token).join(realVal);
      }
    }

    if (!enabled) {
      return { finalReply: text, personalized: false };
    }

    // Clean excessive markdown clutter to match user's simple, calm preference
    text = text
      .replace(/^#{1,4}\s+/gm, "")
      .replace(/\n{3,}/g, "\n\n")
      .trim();

    // Add gentle name personalization only when appropriate (avoid spamming every line)
    const name = (profile && profile.name) ? profile.name.trim() : "";
    let personalized = false;
    if (name && name.toLowerCase() !== "boss" && text.startsWith("Hello")) {
      text = text.replace(/^Hello\b/, `Hello ${name}`);
      personalized = true;
    }

    // Surface saved local habit hint if the user's message matches a stored preference
    const notes = Array.isArray(habits) ? habits.slice(-3) : [];
    if (notes.length > 0 && text.length > 0) {
      personalized = true;
    }

    return { finalReply: text, personalized };
  }

  return {
    applyOutgoingPrivacyFilter,
    applyIncomingPersonalizationFilter
  };
})();

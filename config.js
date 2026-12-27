// ============================================================
// JARVIS Configuration — બધી મુખ્ય સેટિંગ્સ અહીં છે
// ============================================================
window.JARVIS_CONFIG = {
  // ૧. JARVIS ખોલવા માટેનો પાસવર્ડ (Lock Screen)
  appPassword: "2512",

  // ૨. Gemini API Key (Google AI Studioમાંથી: https://aistudio.google.com/apikey)
  // તમે આને નીચે પેસ્ટ કરી શકો અથવા સીધું UI માં ⚙️ Settings માંથી સેવ કરી શકો છો.
  geminiApiKey: "YOUR_GEMINI_API_KEY_HERE",
  geminiModel: "gemini-2.5-flash",

  // ૩. Supabase કનેક્શન
  // તમારી Publishable Key અહીં પહેલેથી ઉમેરી દીધી છે.
  // Project URL (દા.ત. https://xxxx.supabase.co) અહીં અથવા ⚙️ Settings માં ઉમેરો.
  supabaseUrl: "AQ.Ab8RN6JFtFb5t39KM9Zz13jnNq8SVrqfQ88yf9iDMI1eNqZfCw",
  supabasePublishableKey: "sb_publishable_L7w61xKrMvBt4bY_URUkAg_D0nNo6J8",

  // ૪. તમારી પ્રોફાઈલ અને જાણીતી વિગતો (Filter 2 આનો ઉપયોગ કરીને જવાબ સેટ કરે છે)
  userProfile: {
    name: "Boss",
    location: "Gujarat, India",
    preferredLanguage: "Gujarati",
    style: "Simple, calm, direct, smart, no clutter",
    goals: [
      "Personal JARVIS-style AI assistant with voice and live chat",
      "Clean, minimal UI that works directly on GitHub Pages",
      "Strong privacy filters so personal data never leaks to external APIs",
      "PC-to-phone Bluetooth bridge control"
    ],
    preferences: [
      "All project files in one single folder (no subfolders)",
      "Always explain clearly in Gujarati or Romanized Gujarati",
      "Keep answers concise and easy to scan"
    ]
  },

  // ૫. બે ફિલ્ટર ડિફોલ્ટ ચાલુ
  filters: {
    outgoingPrivacyFilter: true,      // Filter 1: API માં પર્સનલ ડેટા જતો અટકાવે
    incomingPersonalizeFilter: true   // Filter 2: API ના જવાબને તમારા મગજ મુજબ સેટ કરે
  }
};

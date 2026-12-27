# JARVIS (JavaScript + Supabase + Dual Filters) — એક જ ફોલ્ડર

આ પ્રોજેક્ટમાં **બધી જ ફાઈલો એક જ મેઈન ફોલ્ડરમાં** છે — અંદર કોઈ પણ નવું સબફોલ્ડર નથી. સીધું **GitHub Pages** પર અપલોડ કરીને ચલાવી શકાય છે.

## ૧. પાસવર્ડ (Lock Screen)
- JARVIS ખોલવા માટેનો પાસવર્ડ: **`2512`**
- Settings (`⚙️`) માંથી તમે તેને ગમે ત્યારે બદલી શકો છો.

## ૨. Supabase Key (પહેલેથી ઉમેરેલી છે)
- તમારી `sb_publishable_L7w61xKrMvBt4bY_URUkAg_D0nNo6J8` કી `config.js` માં પહેલેથી મૂકી દીધી છે.
- બસ Supabase → `Settings → API` માંથી તમારો **Project URL** (`https://xxxx.supabase.co`) કોપી કરીને `config.js` અથવા `⚙️ Settings` માં પેસ્ટ કરી દો.
- Supabase ના `SQL Editor` માં `supabase_setup.sql` ફાઈલનો કોડ પેસ્ટ કરીને **Run** કરો.

## ૩. Gemini API Key ક્યાં નાખવી?
- [Google AI Studio](https://aistudio.google.com/apikey) પરથી તમારી API Key લો.
- JARVIS ખોલીને ઉપર જમણી બાજુ **`⚙️ Settings`** પર ક્લિક કરો → **Gemini API Key** પેસ્ટ કરો → **Save All**.

## ૪. બે ખાસ ફિલ્ટર (Dual Filters)
1. **Filter 1 (Outgoing Privacy Filter):** જો તમે ભૂલથી ફોન નંબર, ઈમેઈલ, આધાર, PAN, કાર્ડ નંબર, API Key કે પાસવર્ડ લખી દો, તો તે Gemini API માં મોકલતા પહેલા `[PHONE_1]`, `[EMAIL_1]` વગેરેથી માસ્ક થઈ જાય છે.
2. **Filter 2 (Incoming Personalization Filter):** API નો જવાબ આવ્યા પછી તમારી સેવ કરેલી પ્રોફાઈલ અને આદતો મુજબ તેને સરળ, સ્પષ્ટ અને તમારા મગજને ગમે તેવો સેટ કરીને બતાવે છે.

## ૫. GitHub Pages પર લાઈવ કેવી રીતે કરવું?
1. GitHub પર નવી Repository બનાવો.
2. આ બધી ફાઈલો સીધી Upload કરો.
3. `Settings → Pages → Branch: main → Save` કરો.
4. મળતી લિંક ખોલો → પાસવર્ડ **`2512`** નાખો → JARVIS ચાલુ!

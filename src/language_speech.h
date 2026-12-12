#ifndef LANGUAGE_H
#define LANGUAGE_H
// Compact English, Polish and Lithuanian menu data. Lithuanian translation based on Vytska’s DP-666 build.
static const char* const myLanguage[3][388] PROGMEM = {
  {
    "English", // 0
    "Rotary direction changed", // 1
    "Please release button", // 2
    "Screen flipped", // 3
    "Calibrate analog meter", // 4
    "USB mode", // 5
    "Encoder set to optical", // 6
    "Encoder set to standard", // 7
    "FM/AM receiver", // 8
    "Tuner: !None!", // 9
    "Volume", // 10
    "Converter", // 11
    "Low band edge", // 12
    "High band edge", // 13
    "FM RF Level offset", // 14
    "Stereo threshold", // 15
    "High Cut corner", // 16
    "Highcut threshold", // 17
    "Low level threshold", // 18
    "Brightness", // 19
    "Set volume", // 20
    "Converter offset", // 21
    "Low band edge", // 22
    "High band edge", // 23
    "Level offset", // 24
    "Stereo separation threshold", // 25
    "High cut corner frequency", // 26
    "High cut threshold", // 27
    "Low level threshold", // 28
    "Display brightness", // 29
    "Off", // 30
    "On", // 31
    "PRESS MODE TO EXIT AND STORE", // 32
    "PRESS BAND TO CLOSE", // 33
    "SCANNING...", // 34
    "Tuner not detected", // 35
    "AM antenna attenuation", // 36
    "FM AGC", // 37
    "Show RDS errors", // 38
    "Language", // 39
    "Choose language", // 40
    "PI locked CT sync", // 41
    "Error! No RDS signal", // 42
    "Softmute FM", // 43
    "Softmute AM", // 44
    "Audio feedback", // 45
    "Region", // 46
    "Europe", // 47
    "USA", // 48
    "Show underscore in RDS", // 49
    "PS only", // 50
    "Wi-Fi active", // 51
    "Configure Wi-Fi", // 52
    "Connect to: ", // 53
    "to configure Wi-Fi", // 54
    "Trying to connect Wi-Fi", // 55
    "FAILED!", // 56
    "CONNECTED!", // 57
    "Stationlist client IP", // 58
    "Show SW wavelength", // 59
    "RDS filter", // 60
    "Show PI errors", // 61
    "Use squelch", // 62
    "Audio level meter", // 63
    "AM Noise blanker", // 64
    "FM Noise blanker", // 65
    "Defaults loaded", // 66
    "Audio output", // 67
    "Allow tuning without\ndeactivating screensaver", // 68
    "Invert display colors", // 69
    "About software", // 70
    "Main code:", // 71
    "Contributors:", // 72
    "Unknown", // 73
    "Screensaver options", // 74
    "Auto Power off", // 75
    "Screen off", // 76
    "Theme", // 77
    "Skin", // 78
    "Detected applications", // 79
    "Min.", // 80
    "Dynamic SPI speed", // 81
    "Scan sensitivity", // 82
    "NONE", // 83
    "Software version", // 84
    "Frequency font", // 85
    "Auto", // 86
    "No AF available", // 87
    "No EON available", // 88
    "No RT+ available", // 89
    "FM default stepsize", // 90
    "Screensaver", // 91
    "Sec", // 92
    "Clock mode", // 93
    "1% brightness", // 94
    "25% brightness", // 95
    "50% brightness", // 96
    "AM RF Level offset", // 97
    "Signalmeter unit", // 98
    "Use AF", // 99
    "Select FM Band", // 100
    "Select AM Band", // 101
    "LW", // 102
    "MW", // 103
    "SW", // 104
    "FM", // 105
    "OIRT", // 106
    "Stop screen wake on tune", // 107
    "Model selector", // 108
    "Base", // 109
    "Portable", // 110
    "Portable touch", // 111
    "Title", // 112
    "Album", // 113
    "Track", // 114
    "Artist", // 115
    "Composition", // 116
    "Movement", // 117
    "Conductor", // 118
    "Composer", // 119
    "Band", // 120
    "Comment", // 121
    "Genre", // 122
    "News", // 123
    "Local news", // 124
    "Stockmarket", // 125
    "Sport", // 126
    "Lottery", // 127
    "Horoscope", // 128
    "Daily Diversion", // 129
    "Health", // 130
    "Event", // 131
    "Scene", // 132
    "Cinema", // 133
    "TV", // 134
    "Date/time", // 135
    "Weather", // 136
    "Traffic", // 137
    "Alarm", // 138
    "Advertisement", // 139
    "Website", // 140
    "Other", // 141
    "Short PS", // 142
    "Long PS", // 143
    "Now", // 144
    "Next", // 145
    "Part", // 146
    "Host", // 147
    "Editor", // 148
    "Frequency", // 149
    "Homepage", // 150
    "Subchannel", // 151
    "Hotline", // 152
    "Studio phone", // 153
    "Phone", // 154
    "SMS studio", // 155
    "SMS", // 156
    "Email hotline", // 157
    "Email studio", // 158
    "Email", // 159
    "Chat", // 160
    "Chat centre", // 161
    "Vote question", // 162
    "Vote centre", // 163
    "Place", // 164
    "Appointment", // 165
    "Identifier", // 166
    "Purchase", // 167
    "Get data", // 168
    "LW/MW default step", // 169
    "Tangerine", // 170
    "Ocean", // 171
    "Indigo", // 172
    "Battery options", // 173
    "Show voltage", // 174
    "Show percentage", // 175
    "RT buffering", // 176
    "Main settings", // 177
    "Audio settings", // 178
    "Display settings", // 179
    "RDS settings", // 180
    "FM settings", // 181
    "AM settings", // 182
    "Connectivity & clock", // 183
    "PRESS MODE TO RETURN", // 184
    "CoChannel Detector", // 185
    "CoChannel Detector\nsensitivity", // 186
    "CoChannel Detector\nthreshold", // 187
    "CoChannel Detector\ncounter", // 188
    "MAIN", // 189
    "AUDIO", // 190
    "DISPLAY", // 191
    "RDS", // 192
    "FM", // 193
    "AM", // 194
    "CONNECT", // 195
    "DX MODE", // 196
    "AUTO MEM", // 197
    "AM AGC", // 198
    "FM deemphasis", // 199
    "Small", // 200
    "Large", // 201
    "All", // 202
    "Fast PS", // 203
    "Default", // 204
    "Mute screen on\nXDRGTK connection", // 205
    "FMSI stereo\nimprovement", // 206
    "Function only available\non TEF6687/6689!", // 207
    "Function not available\non selected skin!", // 208
    "Begin scanning\nmemory channels", // 209
    "Stop scanning\nmemory channels", // 210
    "Wait time", // 211
    "Start DX scanning", // 212
    "FM DX Options", // 213
    "Abort! The start channel\nis marked as skipped.", // 214
    "Auto sort AF", // 215
    "Memory channels", // 216
    "Exclude", // 217
    "Only", // 218
    "Auto cancel scan", // 219
    "Correct PI", // 220
    "Signal", // 221
    "Mute audio\nwhile scanning", // 222
    "AIR", // 223
    "5 sec. bandbutton press", // 224
    "Power off", // 225
    "Screen off", // 226
    "Disabled", // 227
    "None", // 228
    "News", // 229
    "Current Affairs", // 230
    "Information", // 231
    "Sport", // 232
    "Education", // 233
    "Drama", // 234
    "Culture", // 235
    "Science", // 236
    "Varied", // 237
    "Pop Music", // 238
    "Rock Music", // 239
    "Easy Listening", // 240
    "Light Classical", // 241
    "Serious Classical", // 242
    "Other Music", // 243
    "Weather", // 244
    "Finance", // 245
    "Children's Progs", // 246
    "Social Affairs", // 247
    "Religion", // 248
    "Phone-In", // 249
    "Travel", // 250
    "Leisure", // 251
    "Jazz Music", // 252
    "Country Music", // 253
    "National Music", // 254
    "Oldies Music", // 255
    "Folk Music", // 256
    "Documentary", // 257
    "Alarm Test", // 258
    "Alarm!!!", // 259
    "Initial", // 260
    "Always", // 261
    "Show clock", // 262
    "Show long PS", // 263
    "Start frequency", // 264
    "Stop frequency", // 265
    "Start memory channel", // 266
    "Stop memory channel", // 267
    "Only store with RDS", // 268
    "Start auto memory", // 269
    "Auto memory", // 270
    "Stationlist ID", // 271
    "Found", // 272
    "Abort! Out of memorychannels", // 273
    "Abort! User pressed button", // 274
    "Scan finished without errors", // 275
    "Clear memory channels", // 276
    "cleared", // 277
    "Prevent double PI", // 278
    "Range", // 279
    "Full", // 280
    "Wait time on\nsignal only", // 281
    "Press highlighted corner", // 282
    "To calibrate touchscreen", // 283
    "Hold BW button to\nstop DX scanner", // 284
    "Select Bandwidth", // 285
    "Your logbook", // 286
    "Download logbook", // 287
    "Logbook is empty", // 288
    "Go to bottom", // 289
    "Entry added\nto the logbook", // 290
    "Error adding\nentry to the logbook", // 291
    "Clear logbook", // 292
    "Logbook cleared", // 293
    "Clear failed", // 294
    "Can't add entry!\nLogbook is full!", // 295
    "Autologger", // 296
    "Auto DST on NTP time", // 297
    "Set NTP time offset", // 298
    "The logbook contains over 130 entries, which the viewer cannot process. Please download the CSV file to process it.", // 299
    "Canada", // 300
    "Connect this device to a WiFi network to enable remote features.", // 301
    "Configure WiFi", // 302
    "Hidden network", // 303
    "WiFi Network Name", // 304
    "Enter SSID or tap a network above", // 305
    "Password", // 306
    "Enter password", // 307
    "Save and Connect", // 308
    "Scan again", // 309
    "Connecting to", // 310
    "Connected to", // 311
    "You may now close this page.", // 312
    "Could not connect to", // 313
    "Click here to try again", // 314
    "Options", // 315
    "Select WiFi", // 316
    "No networks found. Refresh to scan again.", // 317
    "Credentials Saved", // 318
    "Set XDRGTK password (max 8 characters)", // 319
    "Set rabbitears.info live bandscan user ID", // 320
    "Set rabbitears.info password", // 321
    "ID", // 322
    "DHCP", // 323
    "IP address", // 324
    "Subnet mask", // 325
    "Gateway", // 326
    "Direct tuning", // 327
    "Battery almost empty", // 328
    "PRESS ANY BUTTON TO CLOSE", // 329
    "Input settings", // 330
    "Frequency keypad", // 331
    "INPUT", // 332
    "MODE: BACK", // 333
    "Device settings", // 334
    "DEVICE", // 335
    "Screen settings", // 336
    "SCREEN", // 337
    "Reverse encoder", // 338
    "Optical encoder", // 339
    "Flip screen 180°", // 340
    "Invert colors", // 341
    "Analog meter", // 342
    "Factory reset", // 343
    "No", // 344
    "Yes", // 345
    "Start calibration?", // 346
    "Erase settings\nand presets?", // 347
    "Release all\ncontrols", // 348
    "Full scale", // 349
    "ARS display", // 350
    "On + morse", // 351
    "Speech", // 352
    "Rate", // 353
    "Volume", // 354
    "AM noise reduction", // 355
    "Screen reader", // 356
    "Screen off", // 357
    "SCREEN READER", // 358
    "Voice", // 359
    "English", // 360
    "Polish", // 361
    "Speech detail", // 362
    "Full", // 363
    "Brief", // 364
    "Signal after tuning", // 365
    "Hourly time", // 366
    "Auto radio text", // 367
    "Read after tuning", // 368
    "Auto, short delay", // 369
    "Auto, normal delay", // 370
    "Auto, long delay", // 371
    "Keypad tuning", // 372
    "Current band", // 373
    "On request", // 374
    "Inflection", // 375
    "Pitch", // 376
    "Read usage hints", // 377
    "Read typed digits", // 378
    "Language", // 379
    "Variant", // 380
    "Default", // 381
    "f2", // 382
    "Max", // 383
    "rob", // 384
    "robert", // 385
    "Sandro", // 386
    "Lietuvių" // 387
  },
  {
    "Polski", // 0
    "Kierunek obrotu zmieniony", // 1
    "Zwolnij przycisk", // 2
    "Obrócono ekran", // 3
    "Kalibracja analogowego miernika", // 4
    "Tryb USB", // 5
    "wybrano enkoder optyczny", // 6
    "wybrano standardowy enkoder", // 7
    "Odbiornik FM/AM", // 8
    "Tuner: !Brak!", // 9
    "Głośność", // 10
    "Konwerter", // 11
    "Dolna granica pasma", // 12
    "Górna granica pasma", // 13
    "FM Odchylenie poziomu RF", // 14
    "Próg Stereo", // 15
    "Krawędź dolnoprzep", // 16
    "Próg dolnoprzepust.", // 17
    "Próg niskiego sygnału", // 18
    "Kontrast", // 19
    "Ustaw głośność", // 20
    "Ustaw odchylenie konwertera", // 21
    "Ustaw dolną granicę pasma", // 22
    "Ustaw górną granicę pasma", // 23
    "Ustaw odchylenie sygnału", // 24
    "Ustaw próg separacji Stereo", // 25
    "Częst. gran. filtra dolnoprzep.", // 26
    "Ustaw próg dolnoprzep.", // 27
    "Ustaw dolną granicę sygnału", // 28
    "Ustaw jasność wyświetlacza", // 29
    "Wył.", // 30
    "Włącz.", // 31
    "WCIŚNIJ MODE ABY ZAMKNĄĆ I ZAPISAĆ", // 32
    "NACIŚNIJ BAND ABY ZAMKNĄĆ", // 33
    "SKANOWANIE...", // 34
    "Nie wykryto tunera", // 35
    "Tłumienie anteny AM", // 36
    "FM AGC", // 37
    "Pokaż błędy RDS", // 38
    "Język", // 39
    "Wybierz swój język", // 40
    "Synch. CT przy zablokowanym PI", // 41
    "Błąd! Brak sygnału RDS", // 42
    "Łagodne wyciszanie FM", // 43
    "Łagodne wyciszanie AM", // 44
    "Sygnały dźwiękowe", // 45
    "Region", // 46
    "Europa", // 47
    "USA", // 48
    "Pokaż podkreślenia w RDS", // 49
    "Tylko PS", // 50
    "Wi-Fi aktywne", // 51
    "Konfiguracja Wi-Fi", // 52
    "Połącz z: ", // 53
    "aby skonfigurować Wi-Fi", // 54
    "Próba połączenia z Wi-Fi", // 55
    "BŁĄD.. WiFi wyłączone", // 56
    "POŁĄCZONO!", // 57
    "IP klienta Stationlist", // 58
    "Pokaż długości fal SW", // 59
    "Filtr RDS", // 60
    "Pokaż błędy PI", // 61
    "Użyj blokady szumów", // 62
    "Wskaźnik modulacji", // 63
    "Reduktor szumów AM", // 64
    "Reduktor szumów FM", // 65
    "Załadowano domyślne", // 66
    "Wyjście dźwięku", // 67
    "Stroj. gdy ekran wył.", // 68
    "Odwróć kolory wyświetlacza", // 69
    "O oprogramowaniu", // 70
    "Główny kod:", // 71
    "Współtwórcy:", // 72
    "Nieznany", // 73
    "Opcje wygaszacza", // 74
    "Wyłącznik czasowy", // 75
    "Wyłącz ekran", // 76
    "Motyw", // 77
    "Skórka", // 78
    "Wykryte aplikacje", // 79
    "Min.", // 80
    "Dynam. prędkość SPI", // 81
    "Czułość skanowania", // 82
    "BRAK", // 83
    "Wersja oprogramowania", // 84
    "Czcionka częstotliwości", // 85
    "Auto", // 86
    "AF niedostępny", // 87
    "EON niedostępny", // 88
    "RT+ niedostępny", // 89
    "Minimalny krok FM", // 90
    "Wygaszacz ekranu", // 91
    "Sek", // 92
    "Tryb zegara", // 93
    "1% jasności", // 94
    "25% jasności", // 95
    "50% jasności", // 96
    "Odchylenie poziomu RF AM", // 97
    "Jednostka sygnału", // 98
    "Używaj AF", // 99
    "Wybierz pasmo FM", // 100
    "Wybierz pasmo AM", // 101
    "LW", // 102
    "MW", // 103
    "SW", // 104
    "FM", // 105
    "OIRT", // 106
    "Stroj.gdy ekran wył.", // 107
    "Wybór modelu", // 108
    "Podstawowy", // 109
    "Przenośny", // 110
    "Przenoś. dotyk.", // 111
    "Tytuł", // 112
    "Album", // 113
    "Ścieżka", // 114
    "Wykonawca", // 115
    "Kompozycja", // 116
    "Ruch", // 117
    "Dyrygent", // 118
    "Kompozytor", // 119
    "Grupa", // 120
    "Komentarz", // 121
    "Gatunek", // 122
    "Wiadomości", // 123
    "Lokalne wiadomości", // 124
    "Giełda", // 125
    "Sport", // 126
    "Loteria", // 127
    "Horoskop", // 128
    "Codzienny zwrot", // 129
    "Zdrowie", // 130
    "Wydarzenie", // 131
    "Scena", // 132
    "Kino", // 133
    "TV", // 134
    "Data/Godzina", // 135
    "Pogoda", // 136
    "Wiadom. drogowe", // 137
    "Alarm", // 138
    "Reklama", // 139
    "Strona internet.", // 140
    "Inne", // 141
    "Krótki PS", // 142
    "Długi PS", // 143
    "Teraz", // 144
    "Następnie", // 145
    "Część", // 146
    "Prowadzący", // 147
    "Wydawca", // 148
    "Częstotliwość", // 149
    "Strona domowa", // 150
    "Podkanał", // 151
    "Gorąca linia", // 152
    "Telefon do studia", // 153
    "Telefon", // 154
    "SMS do studia", // 155
    "SMS", // 156
    "Email do gorącej linii", // 157
    "Email do studia", // 158
    "Email", // 159
    "Czat", // 160
    "Centrum czatu", // 161
    "Pytanie do głosowania", // 162
    "Centrum głosowania", // 163
    "Miejsce", // 164
    "Spotkanie", // 165
    "Identyfikator", // 166
    "Zakup", // 167
    "Pobierz dane", // 168
    "Domyślny krok LW/MW", // 169
    "Mandarynka", // 170
    "Ocean", // 171
    "Indygo", // 172
    "Opcje baterii", // 173
    "Pokaż napięcie", // 174
    "Pokaż procent naład.", // 175
    "Buforowanie RT", // 176
    "Główne ustawienia", // 177
    "Ustawienia dźwięku", // 178
    "Ustawienia wyświetlacza", // 179
    "Ustawienia RDS", // 180
    "Ustawienia FM", // 181
    "Ustawienia AM", // 182
    "Łączność i zegar", // 183
    "NACIŚNIJ MODE ABY WRÓCIĆ", // 184
    "Detek. międzykanałowy AM", // 185
    "Czułość detek. międzykanał.", // 186
    "Próg detek. międzykanałowego AM", // 187
    "Licznik detek. międzykanał.", // 188
    "GŁÓWNE", // 189
    "DŹWIĘK", // 190
    "WYŚWIETLACZ", // 191
    "RDS", // 192
    "FM", // 193
    "AM", // 194
    "ŁĄCZNOŚĆ", // 195
    "TRYB DX", // 196
    "AUTO MEM", // 197
    "AM AGC", // 198
    "Deemfaza FM", // 199
    "Małe", // 200
    "Duże", // 201
    "Wszystkie", // 202
    "Szybki PS", // 203
    "Domyslny", // 204
    "Wylacz ekran gdy\npołączony z XDR-GTK", // 205
    "Ulepszenie \nstereo FMSI", // 206
    "Funkcja dostępna tylko\nna TEF6687/6689!", // 207
    "Funkcja niedostępna\nz wybranym motywem!", // 208
    "Rozpocznij skanowanie\nkanałów pamięci", // 209
    "Zatrzymaj skanowanie\nkanałów pamięci", // 210
    "Czas oczekiwania", // 211
    "Rozpocznij skanowanie DX", // 212
    "Opcje FM DX", // 213
    "Błąd! Początkowy kanał\njest pominięty.", // 214
    "Automat. sortowanie AF", // 215
    "Kanały pamięci", // 216
    "Wyklucz", // 217
    "Uwzględnij", // 218
    "Automatyczne\nanulowanie skanowania", // 219
    "Poprawne PI", // 220
    "Sygnał", // 221
    "Wycisz dźwięk\npodczas skanowania", // 222
    "AIR", // 223
    "5 sek. naciśnięcie przyc. BAND", // 224
    "Wyłącz", // 225
    "Wyłącz ekran", // 226
    "Wyłączone", // 227
    "Niezdefiniowany", // 228
    "Wiadomości", // 229
    "Sprawy bieżące", // 230
    "Informacje", // 231
    "Sport", // 232
    "Edukacja", // 233
    "Dramat", // 234
    "Kultura", // 235
    "Nauka", // 236
    "Różne", // 237
    "Muzyka Pop", // 238
    "Muzyka Rock", // 239
    "Muzyka lekka", // 240
    "Lekka muz. klas.", // 241
    "Muz. klas. pow.", // 242
    "Inna muzyka", // 243
    "Pogoda", // 244
    "Finanse", // 245
    "Prog. dla dzieci", // 246
    "Sprawy społeczne", // 247
    "Religia", // 248
    "Telefon.Udział.", // 249
    "Podróże", // 250
    "Czas wolny", // 251
    "Muzyka Jazz", // 252
    "Muzyka Country", // 253
    "Muzyka narodowa", // 254
    "Stare przeboje", // 255
    "Muzyka ludowa", // 256
    "Dokument", // 257
    "Alarm Test", // 258
    "Alarm", // 259
    "Początkowy", // 260
    "Zawsze", // 261
    "Pokaż zegar", // 262
    "Pokaż długi PS", // 263
    "Częstotliwość początkowa", // 264
    "Częstotliwość końcowa", // 265
    "Początkowy kanał pamięci", // 266
    "Końcowy kanał pamięci", // 267
    "Zapisuj tylko z RDS", // 268
    "Rozpocznij auto zapamiętywanie", // 269
    "Auto zapamiętywanie", // 270
    "Identyfikator Stationlist", // 271
    "Znaleziono", // 272
    "Przerywam! Brak wolnych kanałów", // 273
    "Przerywam! Naciśnięto przycisk", // 274
    "Skanowanie zakończone pomyślnie", // 275
    "Wyczyść kanały pamięci", // 276
    "wyczyszczono", // 277
    "Unikaj podwójnego PI", // 278
    "Zakres", // 279
    "Pełne", // 280
    "Czekaj tylko gdy\nwykryto stację", // 281
    "Naciśnij zaznaczony róg", // 282
    "Aby skalibrować ekran", // 283
    "Aby zatrzymać,\nprzytrzymaj przycisk BW", // 284
    "Wybierz szer. pasma", // 285
    "Twój wykaz", // 286
    "Pobierz wykaz", // 287
    "Wykaz jest pusty", // 288
    "Przejdź na dół", // 289
    "Dodano do wykazu", // 290
    "Bład aktualizacji!", // 291
    "Wyczyść wykaz", // 292
    "Wykaz wyczyszczony", // 293
    "Błąd wyczyszczenia", // 294
    "Wykaz pełny!", // 295
    "Autologowanie stacji", // 296
    "Auto czas letni wg NTP", // 297
    "Ustaw odchyl. czasu NTP", // 298
    "Wykaz zawiera ponad 130 wpisów, których przeglądarka nie może pokazać. Pobierz plik CSV, aby je przetworzyć.", // 299
    "Kanada", // 300
    "Połącz to urządzenie z siecią WiFi, aby włączyć funkcje zdalne.", // 301
    "Konfiguruj WiFi", // 302
    "Ukryta sieć", // 303
    "Nazwa sieci WiFi", // 304
    "Wpisz SSID lub wybierz sieć powyżej", // 305
    "Hasło", // 306
    "Wpisz hasło", // 307
    "Zapisz i połącz", // 308
    "Skanuj ponownie", // 309
    "Łączenie z", // 310
    "Połączono z", // 311
    "Możesz teraz zamknąć tę stronę.", // 312
    "Nie można połączyć z", // 313
    "Kliknij tutaj, aby spróbować ponownie", // 314
    "Opcje", // 315
    "Wybierz WiFi", // 316
    "Nie znaleziono sieci. Odśwież, aby skanować ponownie.", // 317
    "Dane zapisane", // 318
    "Ustaw hasło XDRGTK (maks. 8 znaków)", // 319
    "Ustaw ID użytkownika rabbitears.info", // 320
    "Ustaw hasło rabbitears.info", // 321
    "ID", // 322
    "DHCP", // 323
    "IP address", // 324
    "Subnet mask", // 325
    "Gateway", // 326
    "Bezpośrednie strojenie", // 327
    "Battery almost empty", // 328
    "DOWOLNY PRZYCISK: ZAMKNIJ", // 329
    "Ustawienia wejścia", // 330
    "Klawiatura częst.", // 331
    "WEJŚCIE", // 332
    "MODE: WSTECZ", // 333
    "Ustawienia urządzenia", // 334
    "URZĄDZENIE", // 335
    "Ustawienia ekranu", // 336
    "EKRAN", // 337
    "Odwróć kierunek", // 338
    "Enkoder optyczny", // 339
    "Obróć ekran o 180°", // 340
    "Odwróć kolory", // 341
    "Miernik analogowy", // 342
    "Reset fabryczny", // 343
    "Nie", // 344
    "Tak", // 345
    "Rozpocząć kalibrację?", // 346
    "Usunąć ustawienia\ni zapisane stacje?", // 347
    "Zwolnij wszystkie\nprzyciski", // 348
    "Pełna skala", // 349
    "ARS display", // 350
    "Włącz. + morse", // 351
    "Mowa", // 352
    "Prędkość", // 353
    "Głośność", // 354
    "Redukcja zakłóceń AM", // 355
    "Czytnik ekranu", // 356
    "Wygaszanie ekranu", // 357
    "CZYTNIK EKRANU", // 358
    "Głos", // 359
    "Angielski", // 360
    "Polski", // 361
    "Zakres komunikatów", // 362
    "Pełny", // 363
    "Skrócony", // 364
    "Sygnał po dostrojeniu", // 365
    "Czas co godzinę", // 366
    "Automatyczny RadioText", // 367
    "Odczyt po strojeniu", // 368
    "Auto, krótko", // 369
    "Auto, normalnie", // 370
    "Auto, długo", // 371
    "Strojenie klawiaturą", // 372
    "Bieżące pasmo", // 373
    "Na żądanie", // 374
    "Modulacja", // 375
    "Wysokość", // 376
    "Odczytuj wskazówki użytkowania", // 377
    "Odczytuj wpisywane cyfry", // 378
    "Język", // 379
    "Wariant", // 380
    "Domyślny", // 381
    "f2", // 382
    "Max", // 383
    "rob", // 384
    "robert", // 385
    "Sandro", // 386
    "Lietuvių" // 387
  },
  {
    "Lietuvių", // 0
    "Rankenėlės kryptis pakeista", // 1
    "Atleiskite mygtuką", // 2
    "Ekranas apverstas", // 3
    "Kalibruoti analoginį indikatorių", // 4
    "USB režimas", // 5
    "Optinis enkoderis", // 6
    "Standartinis enkoderis", // 7
    "FM ir AM imtuvas", // 8
    "Imtuvas nerastas", // 9
    "Garsumas", // 10
    "Dažnių keitiklis", // 11
    "Apatinė ruožo riba", // 12
    "Viršutinė ruožo riba", // 13
    "FM signalo lygio pataisa", // 14
    "Stereo slenkstis", // 15
    "Aukštųjų dažnių ribojimas", // 16
    "Aukštųjų dažnių ribojimo slenkstis", // 17
    "Silpno signalo slenkstis", // 18
    "Ryškumas", // 19
    "Nustatyti garsumą", // 20
    "Keitiklio poslinkis", // 21
    "Apatinė ruožo riba", // 22
    "Viršutinė ruožo riba", // 23
    "Signalo lygio pataisa", // 24
    "Stereo atskyrimo slenkstis", // 25
    "Aukštųjų dažnių ribojimo dažnis", // 26
    "Aukštųjų dažnių ribojimo slenkstis", // 27
    "Silpno signalo slenkstis", // 28
    "Ekrano ryškumas", // 29
    "Išjungta", // 30
    "Įjungta", // 31
    "MODE – IŠEITI IR IŠSAUGOTI", // 32
    "BAND – UŽDARYTI", // 33
    "IEŠKOMA...", // 34
    "Imtuvas neaptiktas", // 35
    "AM antenos slopinimas", // 36
    "FM AGC", // 37
    "Rodyti RDS klaidas", // 38
    "Kalba", // 39
    "Pasirinkti kalbą", // 40
    "CT sinchronizavimas pagal PI", // 41
    "Klaida! Nėra RDS signalo", // 42
    "FM silpno signalo slopinimas", // 43
    "AM silpno signalo slopinimas", // 44
    "Garsinis grįžtamasis ryšys", // 45
    "Regionas", // 46
    "Europa", // 47
    "JAV", // 48
    "Rodyti pabraukimą RDS tekste", // 49
    "Tik PS", // 50
    "Wi-Fi įjungtas", // 51
    "Konfigūruoti Wi-Fi", // 52
    "Prisijunkite prie: ", // 53
    "Wi-Fi konfigūravimui", // 54
    "Jungiamasi prie Wi-Fi", // 55
    "NEPAVYKO!", // 56
    "PRISIJUNGTA!", // 57
    "Stationlist kliento IP", // 58
    "Rodyti SW bangos ilgį", // 59
    "RDS filtras", // 60
    "Rodyti PI klaidas", // 61
    "Naudoti triukšmo slenkstį", // 62
    "Garso lygio indikatorius", // 63
    "AM impulsinių trukdžių slopinimas", // 64
    "FM impulsinių trukdžių slopinimas", // 65
    "Atkurti numatytieji nustatymai", // 66
    "Garso išvestis", // 67
    "Derinti neišjungiant\nekrano užsklandos", // 68
    "Invertuoti ekrano spalvas", // 69
    "Apie programą", // 70
    "Pagrindinis kodas:", // 71
    "Bendraautoriai:", // 72
    "Nežinoma", // 73
    "Ekrano užsklandos parinktys", // 74
    "Automatinis išsijungimas", // 75
    "Ekranas išjungtas", // 76
    "Tema", // 77
    "Išvaizda", // 78
    "Aptiktos programos", // 79
    "Min.", // 80
    "Dinaminis SPI greitis", // 81
    "Paieškos jautrumas", // 82
    "NĖRA", // 83
    "Programos versija", // 84
    "Dažnio šriftas", // 85
    "Automatinis", // 86
    "Nėra AF", // 87
    "Nėra EON", // 88
    "Nėra RT+", // 89
    "Numatytasis FM žingsnis", // 90
    "Ekrano užsklanda", // 91
    "Sek.", // 92
    "Laikrodžio režimas", // 93
    "1% ryškumas", // 94
    "25% ryškumas", // 95
    "50% ryškumas", // 96
    "AM signalo lygio pataisa", // 97
    "Signalo matavimo vienetas", // 98
    "Naudoti AF", // 99
    "Pasirinkti FM ruožą", // 100
    "Pasirinkti AM ruožą", // 101
    "LW", // 102
    "MW", // 103
    "SW", // 104
    "FM", // 105
    "OIRT", // 106
    "Nežadinti ekrano derinant", // 107
    "Modelio pasirinkimas", // 108
    "Bazinis", // 109
    "Nešiojamasis", // 110
    "Nešiojamasis su jutikliniu ekranu", // 111
    "Pavadinimas", // 112
    "Albumas", // 113
    "Takelis", // 114
    "Atlikėjas", // 115
    "Kūrinys", // 116
    "Kūrinio dalis", // 117
    "Dirigentas", // 118
    "Kompozitorius", // 119
    "Grupė", // 120
    "Komentaras", // 121
    "Žanras", // 122
    "Žinios", // 123
    "Vietinės žinios", // 124
    "Vertybinių popierių rinka", // 125
    "Sportas", // 126
    "Loterija", // 127
    "Horoskopas", // 128
    "Dienos pramogos", // 129
    "Sveikata", // 130
    "Renginys", // 131
    "Scena", // 132
    "Kinas", // 133
    "TV", // 134
    "Data ir laikas", // 135
    "Orai", // 136
    "Eismas", // 137
    "Pavojaus signalas", // 138
    "Reklama", // 139
    "Svetainė", // 140
    "Kita", // 141
    "Trumpas PS", // 142
    "Ilgas PS", // 143
    "Dabar", // 144
    "Toliau", // 145
    "Dalis", // 146
    "Vedėjas", // 147
    "Redaktorius", // 148
    "Dažnis", // 149
    "Pradinis puslapis", // 150
    "Papildomas kanalas", // 151
    "Karštoji linija", // 152
    "Studijos telefonas", // 153
    "Telefonas", // 154
    "Studijos SMS", // 155
    "SMS", // 156
    "Karštosios linijos el. paštas", // 157
    "Studijos el. paštas", // 158
    "El. paštas", // 159
    "Pokalbis", // 160
    "Pokalbių centras", // 161
    "Balsavimo klausimas", // 162
    "Balsavimo centras", // 163
    "Vieta", // 164
    "Susitikimas", // 165
    "Identifikatorius", // 166
    "Pirkimas", // 167
    "Gauti duomenis", // 168
    "Numatytasis LW/MW žingsnis", // 169
    "Mandarinas", // 170
    "Vandenynas", // 171
    "Indigo", // 172
    "Akumuliatoriaus parinktys", // 173
    "Rodyti įtampą", // 174
    "Rodyti procentus", // 175
    "RT buferizavimas", // 176
    "Pagrindiniai nustatymai", // 177
    "Garso nustatymai", // 178
    "Ekrano nustatymai", // 179
    "RDS nustatymai", // 180
    "FM nustatymai", // 181
    "AM nustatymai", // 182
    "Ryšys ir laikrodis", // 183
    "MODE – GRĮŽTI", // 184
    "Bendrakanalių trukdžių detektorius", // 185
    "Bendrakanalių trukdžių\ndetektoriaus jautris", // 186
    "Bendrakanalių trukdžių\ndetektoriaus slenkstis", // 187
    "Bendrakanalių trukdžių\ndetektoriaus skaitiklis", // 188
    "PAGRINDINIAI", // 189
    "GARSAS", // 190
    "EKRANAS", // 191
    "RDS", // 192
    "FM", // 193
    "AM", // 194
    "RYŠYS", // 195
    "DX REŽIMAS", // 196
    "AUTO ATMINTIS", // 197
    "AM AGC", // 198
    "FM deemfazė", // 199
    "Mažas", // 200
    "Didelis", // 201
    "Visi", // 202
    "Greitas PS", // 203
    "Numatytasis", // 204
    "Išjungti ekraną\nprisijungus XDRGTK", // 205
    "FMSI stereo\ngerinimas", // 206
    "Funkcija tik\nTEF6687 ir 6689!", // 207
    "Funkcija neprieinama\npasirinktoje išvaizdoje!", // 208
    "Pradėti atminties\nkanalų paiešką", // 209
    "Stabdyti atminties\nkanalų paiešką", // 210
    "Laukimo laikas", // 211
    "Pradėti DX paiešką", // 212
    "FM DX parinktys", // 213
    "Nutraukta! Pradinis kanalas\npažymėtas praleisti.", // 214
    "Automatiškai rikiuoti AF", // 215
    "Atminties kanalai", // 216
    "Neįtraukti", // 217
    "Tik", // 218
    "Automatiškai nutraukti paiešką", // 219
    "Taisyti PI", // 220
    "Signalas", // 221
    "Nutildyti garsą\npaieškos metu", // 222
    "AIR", // 223
    "BAND laikymas 5 sek.", // 224
    "Išjungti radiją", // 225
    "Išjungti ekraną", // 226
    "Išjungta", // 227
    "Nėra", // 228
    "Žinios", // 229
    "Aktualijos", // 230
    "Informacija", // 231
    "Sportas", // 232
    "Švietimas", // 233
    "Drama", // 234
    "Kultūra", // 235
    "Mokslas", // 236
    "Įvairenybės", // 237
    "Popmuzika", // 238
    "Rokas", // 239
    "Lengva muzika", // 240
    "Lengvoji klasika", // 241
    "Klasikinė muzika", // 242
    "Kita muzika", // 243
    "Orai", // 244
    "Finansai", // 245
    "Vaikų laidos", // 246
    "Socialiniai klausimai", // 247
    "Religija", // 248
    "Klausytojų skambučiai", // 249
    "Kelionės", // 250
    "Laisvalaikis", // 251
    "Džiazas", // 252
    "Kantri muzika", // 253
    "Nacionalinė muzika", // 254
    "Senos dainos", // 255
    "Liaudies muzika", // 256
    "Dokumentika", // 257
    "Pavojaus signalo testas", // 258
    "PAVOJUS!", // 259
    "Pradinis", // 260
    "Visada", // 261
    "Rodyti laikrodį", // 262
    "Rodyti ilgą PS", // 263
    "Pradinis dažnis", // 264
    "Galutinis dažnis", // 265
    "Pradinis atminties kanalas", // 266
    "Galutinis atminties kanalas", // 267
    "Išsaugoti tik su RDS", // 268
    "Pradėti automatinį išsaugojimą", // 269
    "Automatinė atmintis", // 270
    "Stationlist ID", // 271
    "Rasta", // 272
    "Nutraukta! Nebėra atminties kanalų", // 273
    "Nutraukta mygtuku", // 274
    "Paieška baigta be klaidų", // 275
    "Išvalyti atminties kanalus", // 276
    "išvalyta", // 277
    "Vengti pasikartojančio PI", // 278
    "Intervalas", // 279
    "Visas", // 280
    "Laukti tik\nesant signalui", // 281
    "Paspauskite pažymėtą kampą", // 282
    "Jutiklinio ekrano kalibravimui", // 283
    "Laikykite BW, kad\nsustabdytumėte DX paiešką", // 284
    "Pasirinkti filtro juostos plotį", // 285
    "Jūsų žurnalas", // 286
    "Atsisiųsti žurnalą", // 287
    "Žurnalas tuščias", // 288
    "Eiti į apačią", // 289
    "Įrašas pridėtas\nį žurnalą", // 290
    "Klaida pridedant\nįrašą į žurnalą", // 291
    "Išvalyti žurnalą", // 292
    "Žurnalas išvalytas", // 293
    "Išvalyti nepavyko", // 294
    "Nepavyko pridėti!\nŽurnalas pilnas!", // 295
    "Automatinis žurnalas", // 296
    "Automatinis NTP vasaros laikas", // 297
    "NTP laiko poslinkis", // 298
    "Žurnale daugiau nei 130 įrašų. Atsisiųskite CSV failą, kad galėtumėte juos peržiūrėti.", // 299
    "Kanada", // 300
    "Prijunkite įrenginį prie Wi-Fi tinklo nuotolinėms funkcijoms naudoti.", // 301
    "Konfigūruoti Wi-Fi", // 302
    "Paslėptas tinklas", // 303
    "Wi-Fi tinklo pavadinimas", // 304
    "Įveskite SSID arba pasirinkite tinklą", // 305
    "Slaptažodis", // 306
    "Įveskite slaptažodį", // 307
    "Išsaugoti ir prisijungti", // 308
    "Ieškoti dar kartą", // 309
    "Jungiamasi prie", // 310
    "Prisijungta prie", // 311
    "Galite uždaryti šį puslapį.", // 312
    "Nepavyko prisijungti prie", // 313
    "Spustelėkite ir bandykite dar kartą", // 314
    "Parinktys", // 315
    "Pasirinkti Wi-Fi", // 316
    "Tinklų nerasta. Atnaujinkite paiešką.", // 317
    "Prisijungimo duomenys išsaugoti", // 318
    "XDRGTK slaptažodis (iki 8 simbolių)", // 319
    "rabbitears.info paieškos naudotojo ID", // 320
    "rabbitears.info slaptažodis", // 321
    "ID", // 322
    "DHCP", // 323
    "IP adresas", // 324
    "Potinklio kaukė", // 325
    "Tinklo šliuzas", // 326
    "Tiesioginis derinimas", // 327
    "Akumuliatorius beveik išsikrovęs", // 328
    "BET KURIS MYGTUKAS – UŽDARYTI", // 329
    "Įvesties nustatymai", // 330
    "Dažnio klaviatūra", // 331
    "ĮVESTIS", // 332
    "MODE: ATGAL", // 333
    "Įrenginio nustatymai", // 334
    "ĮRENGINYS", // 335
    "Ekrano nustatymai", // 336
    "EKRANAS", // 337
    "Apversti enkoderio kryptį", // 338
    "Optinis enkoderis", // 339
    "Pasukti ekraną 180°", // 340
    "Invertuoti spalvas", // 341
    "Analoginis indikatorius", // 342
    "Gamykliniai nustatymai", // 343
    "Ne", // 344
    "Taip", // 345
    "Pradėti kalibravimą?", // 346
    "Ištrinti nustatymus\nir atminties kanalus?", // 347
    "Atleiskite visus\nvaldiklius", // 348
    "Visa skalė", // 349
    "ARS rodymas", // 350
    "Įjungta ir Morzė", // 351
    "Kalbėjimas", // 352
    "Greitis", // 353
    "Garsumas", // 354
    "AM triukšmo mažinimas", // 355
    "Ekrano skaitytuvas", // 356
    "Išjungti ekraną", // 357
    "EKRANO SKAITYTUVAS", // 358
    "Balsas", // 359
    "Anglų", // 360
    "Lenkų", // 361
    "Kalbėjimo išsamumas", // 362
    "Išsamiai", // 363
    "Trumpai", // 364
    "Signalas po derinimo", // 365
    "Laikas kas valandą", // 366
    "Automatinis radijo tekstas", // 367
    "Skaityti suderinus", // 368
    "Automatiškai, trumpa delsa", // 369
    "Automatiškai, vidutinė delsa", // 370
    "Automatiškai, ilga delsa", // 371
    "Derinimas klaviatūra", // 372
    "Dabartinis ruožas", // 373
    "Paprašius", // 374
    "Intonacija", // 375
    "Tono aukštis", // 376
    "Skaityti naudojimo patarimus", // 377
    "Skaityti įvestus skaitmenis", // 378
    "Kalba", // 379
    "Variantas", // 380
    "Numatytasis", // 381
    "f2", // 382
    "Max", // 383
    "rob", // 384
    "robert", // 385
    "Sandro", // 386
    "Lietuvių" // 387
  },
};
#endif

# VeyraPushFPS privacy policy

VeyraPushFPS has no accounts, no analytics, no telemetry, no advertising and no update check (Steam updates it). It does not collect, store or send
personal data to the VeyraPushFPS project or anyone else. Settings, profiles, recordings and logs stay on your PC
(in VeyraPushFPS's data folder and the folders you choose).

VeyraPushFPS connects to other systems only in these cases:

| When | Where it connects | What is sent | How to avoid it |
|---|---|---|---|
| *Share to Discord*, only when you click it | The Discord webhook address you entered (Discord URLs only) | The recording you chose to share | Leave the webhook address empty |
| *Discord status*, only if you switch it on | The Discord app on your PC (a local connection, no network); Discord then shows it to your friends | While a console's picture plays: the chosen game profile's name (unless you switch that off), the console, the frame rates and when the picture started. Nothing about you is read from Discord | Leave *Discord status* off |
| Remote Play via PSN, only when selected | Sony sign-in and PSN services, then the selected console | Sign in through the browser. The app sends the authorization code to Sony. Access and refresh tokens are encrypted for the current Windows user. The last-source record includes the account ID and console ID to prevent resuming a different account. | Choose LAN, or sign out of PSN in the PlayStation panel to remove the encrypted login |
| PS5 streaming, only when you connect | Your own PS5 on your network | Remote Play pairing and stream data; the PSN account ID you entered is used for pairing and stored encrypted on this PC | Do not use PS5 streaming |
| PC streaming (Moonlight), only when you connect | Your own Sunshine host on your network | Pairing and stream data | Do not use PC streaming |
| Optional Xbox V2 transport | The same Xbox services and your console through WebView2 | The embedded player handles an encrypted WebRTC session. Its browser data is stored in the VeyraPushFPS local application data folder. The native account service keeps the login tokens. | Keep the default V1 transport |
| Xbox streaming, only when you sign in and connect | Microsoft's sign-in and Xbox services, then your Xbox | Your Microsoft sign-in (in Microsoft's own page) and stream data; tokens are stored encrypted on this PC | Do not use Xbox streaming |
| *Go live*, only while you stream | The servers of the platforms you added (Twitch, YouTube, Kick, TikTok, Facebook, Trovo or your own RTMP server) | The video and sound you stream, and that output's stream key. Keys are stored encrypted for your Windows user (DPAPI), never shown again and never written to logs | Do not go live |
| Translation (*Live translation*, and *Read the text on the picture → Translate*) with the **local model**: only when you press *Download model* | GitHub (the program that runs the model) and Hugging Face (the model file) | A normal HTTPS download, once, about 1.1 GB; the files are checked against fixed SHA-256 values. After that the model runs on your PC and the text never leaves it | Do not download the model |
| Translation with **MyMemory**, only if you choose that engine | `api.mymemory.translated.net` | The caption text, or the text you asked to translate, and the two languages | Keep the local model as the engine |
| Translation with a **custom API**, only if you enter one | The address you entered | The caption text or the text you asked to translate, and your API key. The key is kept in memory only and is not saved | Do not enter one |
| Opening a network stream (an address you enter) | The address you entered | A normal media request | Do not open one |
| Links and buttons that open web pages (GitHub, Apex Compute, Veyra, PushFPS, NVIDIA's download page, PSN account ID lookup, Discord) | Your web browser opens the page | Nothing from VeyraPushFPS; the page's own privacy policy applies | Do not click them |

**Reading the text on the picture.** When you ask for it, VeyraPushFPS takes one frame of the picture it shows and
Windows' own text recognition reads it on your PC. The frame is deleted as soon as it is read, the text is not
written to the log, and nothing is sent anywhere. Translating that text is a separate button; what it sends, if
anything, is in the table above.

**Local control and the virtual camera.** Local control is off unless you switch it on. It listens on this PC
only (127.0.0.1), every request needs a token that is stored encrypted for your Windows user, and it makes no
connection to anything outside your PC. The virtual camera is a video device on your PC; VeyraPushFPS sends its
picture nowhere.

**Feedback.** *Settings → Report a problem* copies diagnostic information (version, GPU, source format and
playback statistics) to your clipboard and opens GitHub Issues. Nothing is sent until you paste it into an issue
yourself; read it first and remove anything you don't want to share.

**Third-party components.** The streaming parts (chiaki-ng, moonlight-common-c, libdatachannel) and
Veyra's engine follow the same rules: they only connect when you start a stream. GPU components from
NVIDIA, AMD and Intel run locally.

**PushFPS Native.** Native mode and the PushFPS Native it installs into a game make no network connections. Its own
settings stay in `%LOCALAPPDATA%\PushFPS Native` and beside the game.

**Uninstalling.** Uninstalling VeyraPushFPS in Steam removes the program and its settings folder (it is inside the
program folder). Your recordings stay in the folder you chose. PushFPS Native stays in the games you installed it in
until you remove it there (Native mode, *Remove*).

Questions: open an issue at https://github.com/DosukaSOL/VeyraPushFPS/issues.

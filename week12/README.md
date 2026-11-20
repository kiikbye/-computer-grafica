# 12-апта: бірнеше текстура және араластыру

Базалық бөлім, 1–5 міндетті тапсырма және Қ1–Қ4 қосымша тапсырмалар орындалды.
11-аптадағы `loadTexture` мен камера `common/texture_lab.hpp` арқылы өзгеріссіз ортақ қолданылады.

![Нақты OpenGL кадрларының шолуы](screenshots/contact-sheet.jpg)

## Құрастыру, іске қосу және скриншоттар

Репозиторий түбірінен:

```sh
cmake -S . -B build
cmake --build build --config Release --target week12
build/bin/week12
build/bin/week12 --capture week12/screenshots
```

Windows MinGW үшін `.exe` жалғанады; Visual Studio жолы `build/bin/Release/week12.exe`.
GLFW/GLM алғашқы конфигурацияда интернеттен жүктеледі. `ASSET_DIR` арқылы суреттер кез келген жұмыс бумасынан табылады.
Барлық PNG — құрастырылған C++ бағдарламасының нақты OpenGL framebuffer кадрлары (`glReadPixels`), иллюстрация емес.
Қате тәжірибелер normal режимнен оқшауланған; U/I өшіру texture binding пен sampler-ді дұрыс қалпына келтіреді.

## Басқару

| Перне | Әрекет |
|---|---|
| WASD, Space, Shift, Ctrl | Камераны жылжыту, Ctrl — екі есе жылдам |
| Тінтуір / дөңгелек | Бағыт / FOV 5–90° |
| Tab / R / Esc | Курсор / камераны қалпына келтіру / шығу |
| Up / Down | blend мәні: ±0.5×dt, соңында clamp(0,1) |
| 1–9 | mix, multiply, add, clamp-add, decal, gradient, smoothstep, үш texture, айналатын logo |
| B | sin(time) арқылы автоматты blend қосу/өшіру; edge-triggered toggle |
| F | Әр жаққа бөлек blend: f/5.0 |
| U / I | Қате texture unit / қате sampler ID тәжірибесі |
| F12 | `screenshots/manual.png` сақтау |

Негізгі blend және режим терезе атауында көрсетіледі. B өшірулі кезде коэффициентті Up/Down басқарады.

## Базалық бөлім

`glUseProgram`-нан кейін sampler-лерге unit индекстері беріледі: `texture1=0`, `texture2=1`.
Әр кадрда `glActiveTexture(GL_TEXTURE0/1)` тиісті `glBindTexture`-дан бұрын шақырылады.
Fragment shader: `mix(a,b,blend)`; бір ортақ UV жиыны. Коэффициенттің өзгерісі FPS-ке тәуелсіз.
`01-blend-0.png` — жәшік, `02-blend-05.png` — 50/50, `03-blend-1.png` — өрнек.

## 1-тапсырма: unit-терді шатастыру

Тәжірибе алдында 0–3 unit босатылып, active unit 0-ге орнатылады. Екі қалыпты `glActiveTexture` шақыруы өткізіледі.
Сонда екі `glBindTexture` бір unit-ке түседі:

```text
texture1 sampler = 0 ---> unit 0 ---> pattern (tex2), container ығыстырылды
texture2 sampler = 1 ---> unit 1 ---> 0, толық текстура жоқ ---> қара sample
```

`04-broken-units.png`: blend=0 болғанда өрнек көрінеді.
`04b-broken-units-blend-1.png`: blend=1 болғанда қара куб шығады.
Аралық blend өрнекті қараға қарай бәсеңдетеді. `glGetIntegerv(GL_TEXTURE_BINDING_2D)` нәтижелері логта бар.
Егер тәжірибе таза күйден басталмаса, бұрынғы binding сақталып басқа нәтиже шығуы мүмкін.

PDF-те бір сөйлем «екі жағдайда да tex2 көрінеді» дейді, бірақ сол абзац unit 1 қара оқитынын да айтады.
`mix(a,b,1)=b` болғандықтан, бос unit 1 жағдайында екінші нәтиже қара болады. Мұнда нақты рендер көрсетілді.
Қалыпты бағдарламада active/bind реті қалпына келтірілген.

## 2-тапсырма: texture ID мен unit индексі

Осы іске қосудағы нақты ID: **tex1=1, tex2=2, logo=3**; `screenshots/run.log` ішіндегі басылыммен тексерілген.
Бұл мәндер OpenGL texture объект атаулары, unit нөмірі емес және басқа іске қосуда басқаша болуы мүмкін.
`05-wrong-id.png` кезінде `texture2=tex2=2` деп беріледі, ал pattern тек unit 1-де тұр.
Unit 2 осы тәжірибеде бос болғандықтан blend=1 кезінде қара cube шығады. Sampler uniform-ның нақты 2 мәні де логта тексеріледі.

Егер tex2 кездейсоқ 1 болса, қате код уақытша дұрыс көрінуі мүмкін. Жаңа объект ертерек жасалса немесе texture ID-лері қайта қолданылса,
ID мен unit сәйкестігі бұзылады. Қате үшін міндетті түрде үшінші texture керек емес: осы іске қосуда екінші texture ID-і 2 болғандықтан бірден көрінді.
Дұрыс код: `glUniform1i(texture2Loc, 1)`. Рұқсат етілген диапазондағы қате unit көбіне GL қатесін туғызбайды, бірақ басқа суретті оқиды.
Шектен тыс unit индексі үшін draw-time validation қателері де мүмкін.

## 3-тапсырма: төрт араластыру тәсілі

| Әдіс | Формула | Скриншот |
|---|---|---|
| Сызықтық | `mix(a,b,0.5)` | `02-blend-05.png` |
| Көбейту | `a*b` | `06-multiply.png` |
| Қосу | `a+b` | `07-add.png` |
| Шектелген қосу | `clamp(a+b,0,1)` | `07b-clamp-add.png` |

Әр арна үшін 0≤a,b≤1 болса, `a*b≤a` және `a*b≤b`; сондықтан көбейту бастапқы түстерді жарықтата алмайды.
Multiply кір/дақ, көлеңке имитациясына; add жалын, жарқыл, сәуле әсеріне қолайлы.
0 немесе 1 мәндері теңдік беретін шеткі жағдайлар; әдеттегі аралық мәндер қоюланады.

PDF-тегі «clamp ақ түсті түзетеді» сипаттамасына ескерту: қалыпты normalized framebuffer 1-ден асқан мәнді
өзі де шектейді, сондықтан add пен clamp-add PNG-лері бірдей көрінеді. Clamp жоғалған түсті қайтармайды.
HDR float framebuffer-де clamp жоқ мәндерді сақтап, кейін tone mapping жасауға болады; осы жұмыс әдеттегі LDR framebuffer қолданады.

## 4-тапсырма: альфалы логотип

5 режимінде екінші sampler pattern орнына төрт арналы `logo.png` алады.
`FragColor=mix(base,decal,decal.a)` әр фрагментке жеке коэффициент береді:

| Альфа | Нәтиже |
|---|---|
| a=0 | Тек жәшік |
| a=1 | Тек логотип түсі |
| 0<a<1 | Жәшік пен логотиптің жұмсақ ауысуы, негізінен шетте |

`08-decal.png` — мөлдір фонды призма жәшіктің үстінде. Терминалда `channels: 4` жазылады.
Мөлдір RGBA сурет RGB ретінде жүктелмейді. Shader ішіндегі compositing үшін fixed-function GL_BLEND қажет емес:
жәшік пен логотип бір фрагментте араластырылады.

## 5-тапсырма: кеңістіктік ауысу

`09-gradient.png`: `t=vTexCoord.y`, төменде жәшік, жоғарыда өрнек, бүкіл 0..1 бойынша ауысу.
`10-smoothstep.png`: `t=smoothstep(0.3,0.7,vTexCoord.y)`, ауысу тек ортаңғы жолақта және шекара туындылары жұмсақ.
Мұны terrain-дегі шөп/тас, қар сызығы, биіктік бойынша бояу және material transitions үшін қолданады.
Біркелкі емес ауысу үшін үшінші grayscale blend map не procedural noise-тан t алуға болады;
масканы threshold/smoothstep арқылы өңдеп табиғи шекара жасауға болады.

## Қосымша тапсырмалар

| Тапсырма | Іске асыру және дәлел |
|---|---|
| Қ1: үш текстура | Unit 0=container, 1=pattern, 2=logo; `mix(mix(a,b,blend),decal,decal.a)`; `11-three-textures.png` |
| Қ2: автоматты ауысу | `0.5+0.5*sin(time)`, B toggle; `12-auto-time-0.png` (0.5), `13-auto-time-pi2.png` (1.0) |
| Қ3: әр жақ | Алты `glDrawArrays`, `blend=f/5.0`; `14-per-face.png`, `14b-per-face-rear.png` |
| Қ4: logo айналдыру | UV ортасы 0.5, sin/cos айналдыру, GL_CLAMP_TO_BORDER және (0,0,0,0); `15-rotating-logo.png` |

`16-rear-faces.png` қалған жақтардың да текстураланғанын көрсетеді.

## Материалдар мен тексеру

PDF-терге бастапқы PNG-лер тіркелмеген, сондықтан 512×512 RGB container/pattern және RGBA logo өзіміз жасалды.
Логотиптің жұмсақ шеттері бар; PDF-тегі бастапқы суретке қатысты «19 мың» санын бұл басқа суретке телімейміз.
Қайта генерациялау: `python tools/generate_assets.py` (Pillow).

Нақты GPU, OpenGL нұсқасы, жүктелген сурет өлшемдері/арналары, ID-лер, қате unit тексерулері — `screenshots/run.log` ішінде.
Шолу: `screenshots/contact-sheet.jpg`. Тексеру: `python tools/verify_captures.py`.
Скрипт mix арифметикасын, broken unit нәтижелерін, қара/fixed кубты және add/clamp бірдейлігін нақты PNG пиксельдерімен салыстырады.
Анықтама: [Khronos glTexParameter](https://wikis.khronos.org/opengl/GLAPI/glTexParameter),
[Khronos glUniform](https://wikis.khronos.org/opengl/GLAPI/glUniform).

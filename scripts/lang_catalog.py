#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Single source of the game's translations. Run it to write android/app/src/main/assets/lang/ru.txt and uk.txt.
Entry = (English, Russian, Ukrainian). "{}" matches any text in the English key and is replaced in order in the translation.
Keys match case-insensitively; letters are drawn as capitals by the Cyrillic font anyway."""
import os, sys
E = []
def a(en, ru, uk): E.append((en, ru, uk))

# ---------------- settings: categories ----------------
a("VIDEO","ВИДЕО","ВІДЕО"); a("BLUR","РАЗМЫТИЕ","РОЗМИТТЯ"); a("AUDIO","ЗВУК","ЗВУК"); a("CONTROLS","УПРАВЛЕНИЕ","КЕРУВАННЯ")
a("ACCESS","ДОСТУП","ДОСТУПНІСТЬ"); a("ADVANCED","ДОПОЛНИТЕЛЬНО","ДОДАТКОВО")
a("DISPLAY","ЭКРАН","ЕКРАН"); a("IMAGE","ИЗОБРАЖЕНИЕ","ЗОБРАЖЕННЯ")
a("3D RESOLUTION","РАЗРЕШЕНИЕ 3D","РОЗДІЛЬНІСТЬ 3D")
a("Resolution of the 3D view. 100% is native; lower values render the 3D picture smaller and scale it up. The HUD stays sharp.",
  "Разрешение 3D-картинки. 100% — родное; меньшие значения рисуют 3D меньше и растягивают его. Интерфейс остаётся чётким.",
  "Роздільність 3D-картинки. 100% — рідна; менші значення малюють 3D меншим і розтягують його. Інтерфейс залишається чітким.")
a("100% NATIVE","100% РОДНОЕ","100% РІДНА")
a("UPSCALING","УЛУЧШЕНИЕ МАСШТАБА","ПОКРАЩЕННЯ МАСШТАБУ")
a("For a lowered 3D resolution. FSR 1.0: spatial. LITE: cheap temporal. FULL: FSR 2.2, newer GPUs. LITE and FULL also smooth edges at 100%.",
  "Для сниженного разрешения 3D. FSR 1.0: пространственный. LITE: лёгкий временной. FULL: FSR 2.2, для новых GPU. LITE и FULL также сглаживают края при 100%.",
  "Для зниженої роздільності 3D. FSR 1.0: просторовий. LITE: легкий часовий. FULL: FSR 2.2, для нових GPU. LITE і FULL також згладжують краї за 100%.")
a("OFF","ВЫКЛ","ВИМК"); a("ON","ВКЛ","УВІМК"); a("LITE","ЛЁГКИЙ","ЛЕГКИЙ"); a("FULL","ПОЛНЫЙ","ПОВНИЙ"); a("FSR 1.0","FSR 1.0","FSR 1.0")
a("UI SIZE","РАЗМЕР ИНТЕРФЕЙСА","РОЗМІР ІНТЕРФЕЙСУ")
a("Size of the HUD and the old menus. These settings keep their own touch-friendly size.",
  "Размер HUD и старых меню. Эти настройки сохраняют свой размер, удобный для касаний.",
  "Розмір HUD і старих меню. Ці налаштування зберігають свій розмір, зручний для дотиків.")
a("FPS LIMIT","ЛИМИТ FPS","ЛІМІТ FPS")
a("Frame rate cap. Above 60 or unlimited switches VSYNC off so a 60 Hz panel does not hold it back.",
  "Ограничение частоты кадров. Выше 60 или без лимита отключает VSYNC, чтобы 60-герцовый экран не сдерживал игру.",
  "Обмеження частоти кадрів. Вище 60 або без ліміту вимикає VSYNC, щоб 60-герцовий екран не стримував гру.")
a("UNLIMITED","БЕЗ ЛИМИТА","БЕЗ ЛІМІТУ")
a("Sync to the display refresh. Turn off for more than 60 FPS.","Синхронизация с частотой экрана. Выключите для более 60 FPS.","Синхронізація з частотою екрана. Вимкніть для понад 60 FPS.")
a("PERFORMANCE MODE","РЕЖИМ ПРОИЗВОДИТЕЛЬНОСТИ","РЕЖИМ ПРОДУКТИВНОСТІ")
a("BALANCED 60, MAXIMUM 120 (VSYNC off) or BATTERY 30. Sets the FPS limit and VSYNC; no quality changes.",
  "СБАЛАНСИРОВАННЫЙ 60, МАКСИМУМ 120 (VSYNC выкл) или ЭКОНОМИЯ 30. Задаёт лимит FPS и VSYNC; качество не меняется.",
  "ЗБАЛАНСОВАНИЙ 60, МАКСИМУМ 120 (VSYNC вимк) або ЕКОНОМІЯ 30. Задає ліміт FPS і VSYNC; якість не змінюється.")
a("BALANCED 60","СБАЛАНС. 60","ЗБАЛАНС. 60"); a("MAXIMUM 120","МАКСИМУМ 120","МАКСИМУМ 120"); a("BATTERY 30","ЭКОНОМИЯ 30","ЕКОНОМІЯ 30")
a("FIELD OF VIEW","ПОЛЕ ЗРЕНИЯ","ПОЛЕ ЗОРУ"); a("Camera field of view in degrees.","Угол обзора камеры в градусах.","Кут огляду камери в градусах.")
a("GAMMA","ГАММА","ГАММА"); a("Black level. Raise it if dark areas are too dark.","Уровень чёрного. Повысьте, если тёмные места слишком тёмные.","Рівень чорного. Підвищте, якщо темні місця занадто темні.")
a("ULTRAWIDE MODE","УЛЬТРАШИРОКИЙ РЕЖИМ","УЛЬТРАШИРОКИЙ РЕЖИМ")
a("Condense the HUD towards the centre of a very wide screen.","Сдвигает HUD к центру очень широкого экрана.","Зсуває HUD до центру дуже широкого екрана.")
a("ORIGINAL PARTICLES","ОРИГИНАЛЬНЫЕ ЧАСТИЦЫ","ОРИГІНАЛЬНІ ЧАСТИНКИ"); a("Keep the original visual effects.","Оставить оригинальные визуальные эффекты.","Залишити оригінальні візуальні ефекти.")
a("TEXTURE FILTERING","ФИЛЬТРАЦИЯ ТЕКСТУР","ФІЛЬТРАЦІЯ ТЕКСТУР")
a("LINEAR is smooth; NEAREST keeps the original blocky look.","ЛИНЕЙНАЯ — плавная; БЛИЖАЙШАЯ сохраняет оригинальную угловатость.","ЛІНІЙНА — плавна; НАЙБЛИЖЧА зберігає оригінальну кутастість.")
a("LINEAR","ЛИНЕЙНАЯ","ЛІНІЙНА"); a("NEAREST","БЛИЖАЙШАЯ","НАЙБЛИЖЧА")
a("DITHERING","ДИТЕРИНГ","ДИТЕРИНГ"); a("Reduces colour banding.","Уменьшает полосы на градиентах цвета.","Зменшує смуги на градієнтах кольору.")
a("MOTION BLUR","РАЗМЫТИЕ ДВИЖЕНИЯ","РОЗМИТТЯ РУХУ")
a("Blurs the 3D view while the camera moves; the HUD and the weapon stay sharp. OFF costs nothing. Changing a value below switches a preset to CUSTOM.",
  "Размывает 3D при движении камеры; HUD и оружие остаются чёткими. ВЫКЛ ничего не стоит. Изменение значения ниже переключает пресет на СВОЙ.",
  "Розмиває 3D під час руху камери; HUD і зброя залишаються чіткими. ВИМК нічого не коштує. Зміна значення нижче перемикає пресет на ВЛАСНИЙ.")
a("LOW","НИЗКОЕ","НИЗЬКЕ"); a("MEDIUM","СРЕДНЕЕ","СЕРЕДНЄ"); a("HIGH","ВЫСОКОЕ","ВИСОКЕ"); a("ULTRA","УЛЬТРА","УЛЬТРА"); a("CUSTOM","СВОЁ","ВЛАСНЕ")
a("BLUR INTENSITY","СИЛА РАЗМЫТИЯ","СИЛА РОЗМИТТЯ"); a("How long the streaks are, up to 120%. Independent of the frame rate.","Длина полос, до 120%. Не зависит от частоты кадров.","Довжина смуг, до 120%. Не залежить від частоти кадрів.")
a("CAMERA BLUR","РАЗМЫТИЕ КАМЕРЫ","РОЗМИТТЯ КАМЕРИ"); a("Blur when you turn the camera. 0% removes it.","Размытие при повороте камеры. 0% убирает его.","Розмиття під час повороту камери. 0% прибирає його.")
a("MOVEMENT BLUR","РАЗМЫТИЕ ПРИ ХОДЬБЕ","РОЗМИТТЯ ПРИ ХОДІ")
a("Blur from walking and strafing (near things streak more). Vulkan only. Above 0% costs extra GPU time; 0% uses the faster rotation-only path.",
  "Размытие от ходьбы и стрейфа (близкие объекты размываются сильнее). Только Vulkan. Выше 0% требует больше времени GPU; 0% использует более быстрый путь только для поворота.",
  "Розмиття від ходьби та стрейфу (близькі об'єкти розмиваються сильніше). Лише Vulkan. Понад 0% потребує більше часу GPU; 0% використовує швидший шлях лише для повороту.")
a("BLUR SAMPLES","ВЫБОРКИ РАЗМЫТИЯ","ВИБІРКИ РОЗМИТТЯ")
a("Most taps per pixel. Fast pixels use up to this many, slow ones fewer. Fewer is faster.","Максимум выборок на пиксель. Быстрые пиксели используют до этого числа, медленные — меньше. Меньше — быстрее.","Максимум вибірок на піксель. Швидкі пікселі використовують до цього числа, повільні — менше. Менше — швидше.")
a("HIGH QUALITY BLUR","ВЫСОКОЕ КАЧЕСТВО РАЗМЫТИЯ","ВИСОКА ЯКІСТЬ РОЗМИТТЯ")
a("ON also stops your weapon and nearer objects from smearing into the background (movement blur only). OFF is the cheapest.",
  "ВКЛ также не даёт оружию и ближним объектам размазываться по фону (только размытие при ходьбе). ВЫКЛ — самый дешёвый вариант.",
  "УВІМК також не дає зброї та ближнім об'єктам розмазуватися по тлу (лише розмиття при ході). ВИМК — найдешевший варіант.")
a("EFFECT RESOLUTION","РАЗРЕШЕНИЕ ЭФФЕКТА","РОЗДІЛЬНІСТЬ ЕФЕКТУ")
a("Resolution of the blur itself: FULL is sharpest, HALF is the cheapest. The 3D image keeps its own resolution.","Разрешение самого размытия: ПОЛНОЕ — самое чёткое, ПОЛОВИНА — самое дешёвое. 3D-картинка сохраняет своё разрешение.","Роздільність самого розмиття: ПОВНА — найчіткіша, ПОЛОВИНА — найдешевша. 3D-картинка зберігає свою роздільність.")
a("HALF","ПОЛОВИНА","ПОЛОВИНА")
a("MASTER VOLUME","ОБЩАЯ ГРОМКОСТЬ","ЗАГАЛЬНА ГУЧНІСТЬ"); a("Volume of everything.","Громкость всего.","Гучність усього.")
a("MUSIC VOLUME","ГРОМКОСТЬ МУЗЫКИ","ГУЧНІСТЬ МУЗИКИ"); a("Volume of the background music.","Громкость фоновой музыки.","Гучність фонової музики.")
a("TOUCH SCREEN","СЕНСОРНЫЙ ЭКРАН","СЕНСОРНИЙ ЕКРАН"); a("TOUCH BUTTONS","СЕНСОРНЫЕ КНОПКИ","СЕНСОРНІ КНОПКИ")
a("ALWAYS ON: always show the on-screen controls. AUTO: hide them while a controller is connected. OFF: no on-screen controls.",
  "ВСЕГДА: всегда показывать кнопки на экране. АВТО: скрывать, пока подключён геймпад. ВЫКЛ: без экранных кнопок.",
  "ЗАВЖДИ: завжди показувати кнопки на екрані. АВТО: ховати, поки підключено геймпад. ВИМК: без екранних кнопок.")
a("ALWAYS ON","ВСЕГДА","ЗАВЖДИ"); a("AUTO","АВТО","АВТО")
a("DYNAMIC LEFT STICK","ДИНАМИЧЕСКИЙ ЛЕВЫЙ СТИК","ДИНАМІЧНИЙ ЛІВИЙ СТІК")
a("ON: the stick appears under your thumb on the left. OFF: it stays put. Zone and size: tap the gear on the touch controls, then STICK ZONE.",
  "ВКЛ: стик появляется под большим пальцем слева. ВЫКЛ: остаётся на месте. Зона и размер: нажмите шестерёнку на сенсорных кнопках, затем ЗОНА СТИКА.",
  "УВІМК: стік з'являється під великим пальцем ліворуч. ВИМК: залишається на місці. Зона та розмір: натисніть шестірню на сенсорних кнопках, потім ЗОНА СТІКА.")
a("CAMERA SENSITIVITY","ЧУВСТВИТЕЛЬНОСТЬ КАМЕРЫ","ЧУТЛИВІСТЬ КАМЕРИ"); a("How far the camera turns for a swipe on the touch screen.","Насколько поворачивается камера при свайпе по сенсорному экрану.","Наскільки повертається камера при свайпі по сенсорному екрану.")
a("AIMING","ПРИЦЕЛИВАНИЕ","ПРИЦІЛЮВАННЯ"); a("INVERT LOOK","ИНВЕРСИЯ ОБЗОРА","ІНВЕРСІЯ ОГЛЯДУ"); a("Invert the vertical camera axis.","Инвертировать вертикальную ось камеры.","Інвертувати вертикальну вісь камери.")
a("AIM ASSIST","ПОМОЩЬ В ПРИЦЕЛИВАНИИ","ДОПОМОГА У ПРИЦІЛЮВАННІ"); a("Helps to target enemies.","Помогает целиться во врагов.","Допомагає цілитися у ворогів.")
a("GAMEPAD","ГЕЙМПАД","ГЕЙМПАД"); a("LOOK SENSITIVITY","ЧУВСТВИТЕЛЬНОСТЬ ОБЗОРА","ЧУТЛИВІСТЬ ОГЛЯДУ"); a("Camera speed with a controller.","Скорость камеры с геймпадом.","Швидкість камери з геймпадом.")
a("LOOK ACCELERATION","УСКОРЕНИЕ ОБЗОРА","ПРИСКОРЕННЯ ОГЛЯДУ"); a("How much a hard push on the stick speeds the camera up.","Насколько сильное отклонение стика ускоряет камеру.","Наскільки сильне відхилення стіка прискорює камеру.")
a("VIBRATION","ВИБРАЦИЯ","ВІБРАЦІЯ"); a("Controller vibration.","Вибрация геймпада.","Вібрація геймпада.")
a("KEY BINDINGS","НАЗНАЧЕНИЕ КЛАВИШ","ПРИЗНАЧЕННЯ КЛАВІШ"); a("Change the controller and keyboard bindings.","Изменить назначение кнопок геймпада и клавиатуры.","Змінити призначення кнопок геймпада та клавіатури.")
a("HITMARKERS","МАРКЕРЫ ПОПАДАНИЯ","МАРКЕРИ ВЛУЧАННЯ"); a("Show a mark on the HUD when you hit an enemy.","Показывать отметку на HUD при попадании во врага.","Показувати позначку на HUD при влучанні у ворога.")
a("TEXT BACKDROP","ПОДЛОЖКА ТЕКСТА","ПІДКЛАДКА ТЕКСТУ"); a("Opacity of the dark box behind HUD text.","Непрозрачность тёмной подложки под текстом HUD.","Непрозорість темної підкладки під текстом HUD.")
a("ACCESSIBLE COLORS","ДОСТУПНЫЕ ЦВЕТА","ДОСТУПНІ КОЛЬОРИ"); a("More distinct player colors for better visibility.","Более различимые цвета игроков для лучшей видимости.","Більш помітні кольори гравців для кращої видимості.")
a("FORBID WHITE FLASHES","БЕЗ БЕЛЫХ ВСПЫШЕК","БЕЗ БІЛИХ СПАЛАХІВ"); a("Replace the white screen flashes with another color.","Заменить белые вспышки экрана другим цветом.","Замінити білі спалахи екрана іншим кольором.")
a("MONTH SPOOF","ПОДМЕНА МЕСЯЦА","ПІДМІНА МІСЯЦЯ"); a("Make the game believe it is another month (only the host matters).","Заставить игру считать, что сейчас другой месяц (важен только хост).","Змусити гру вважати, що зараз інший місяць (важливий лише хост).")
a("REAL TIME","РЕАЛЬНОЕ ВРЕМЯ","РЕАЛЬНИЙ ЧАС")
for en,ru,uk in [("JANUARY","ЯНВАРЬ","СІЧЕНЬ"),("FEBRUARY","ФЕВРАЛЬ","ЛЮТИЙ"),("MARCH","МАРТ","БЕРЕЗЕНЬ"),("APRIL","АПРЕЛЬ","КВІТЕНЬ"),("MAY","МАЙ","ТРАВЕНЬ"),
    ("JUNE","ИЮНЬ","ЧЕРВЕНЬ"),("JULY","ИЮЛЬ","ЛИПЕНЬ"),("AUGUST","АВГУСТ","СЕРПЕНЬ"),("SEPTEMBER","СЕНТЯБРЬ","ВЕРЕСЕНЬ"),("OCTOBER","ОКТЯБРЬ","ЖОВТЕНЬ"),
    ("NOVEMBER","НОЯБРЬ","ЛИСТОПАД"),("DECEMBER","ДЕКАБРЬ","ГРУДЕНЬ")]: a(en,ru,uk)
a("CROSSHAIR DOT","ТОЧКА ПРИЦЕЛА","ТОЧКА ПРИЦІЛУ"); a("Add a dot to the middle of the crosshair.","Добавить точку в центр прицела.","Додати точку в центр прицілу.")
a("CAMERA BOB","ПОКАЧИВАНИЕ КАМЕРЫ","ХИТАННЯ КАМЕРИ"); a("Strength of the camera bob and roll. 0% turns it off.","Сила покачивания и крена камеры. 0% отключает.","Сила хитання та крену камери. 0% вимикає.")
a("SPRINT MELEE DIVE","НЫРОК ПРИ УДАРЕ В СПРИНТЕ","НИРОК ПРИ УДАРІ В СПРИНТІ"); a("Dive when you use melee while sprinting.","Нырять при ударе ножом во время спринта.","Пірнати при ударі ножем під час спринту.")
a("SYSTEM","СИСТЕМА","СИСТЕМА"); a("GRAPHICS API","ГРАФИЧЕСКИЙ API","ГРАФІЧНИЙ API")
a("Vulkan (default) or GLES2. The game never switches by itself. Restart the app to apply.","Vulkan (по умолчанию) или GLES2. Игра никогда не переключается сама. Перезапустите приложение для применения.","Vulkan (за замовчуванням) або GLES2. Гра ніколи не перемикається сама. Перезапустіть застосунок для застосування.")
a("PRE-ROTATION","ПРЕДПОВОРОТ","ПОПЕРЕДНІЙ ПОВОРОТ"); a("Vulkan: present with the screen rotation (good for Mali). Restart the app after changing.","Vulkan: вывод с поворотом экрана (хорошо для Mali). Перезапустите приложение после изменения.","Vulkan: виведення з поворотом екрана (добре для Mali). Перезапустіть застосунок після зміни.")
a("SHOW FPS","ПОКАЗЫВАТЬ FPS","ПОКАЗУВАТИ FPS"); a("Show the real frame rate on screen.","Показывать реальную частоту кадров на экране.","Показувати реальну частоту кадрів на екрані.")
a("PERFORMANCE LOG","ЖУРНАЛ ПРОИЗВОДИТЕЛЬНОСТИ","ЖУРНАЛ ПРОДУКТИВНОСТІ"); a("Write a performance log while playing.","Вести журнал производительности во время игры.","Вести журнал продуктивності під час гри.")
a("OFFSCREEN BENCHMARK","ТЕСТ БЕЗ ВЫВОДА НА ЭКРАН","ТЕСТ БЕЗ ВИВЕДЕННЯ НА ЕКРАН")
a("Renders 600 frames without presenting them. See renderer-benchmark.csv; use a demo for a repeatable load.","Рендерит 600 кадров без вывода на экран. Смотрите renderer-benchmark.csv; для повторяемой нагрузки используйте демо.","Рендерить 600 кадрів без виведення на екран. Дивіться renderer-benchmark.csv; для повторюваного навантаження використовуйте демо.")
a("NETWORK AND DEVELOPER","СЕТЬ И РАЗРАБОТЧИК","МЕРЕЖА ТА РОЗРОБНИК"); a("LAN COMPATIBILITY","СОВМЕСТИМОСТЬ LAN","СУМІСНІСТЬ LAN")
a("ON = original networking. Try it if joining a co-op game fails.","ВКЛ = оригинальная сеть. Попробуйте, если не удаётся войти в кооператив.","УВІМК = оригінальна мережа. Спробуйте, якщо не вдається увійти в кооператив.")
a("OPEN CONSOLE","ОТКРЫТЬ КОНСОЛЬ","ВІДКРИТИ КОНСОЛЬ"); a("Open the developer console.","Открыть консоль разработчика.","Відкрити консоль розробника.")
a("NOT SUPPORTED","НЕ ПОДДЕРЖИВАЕТСЯ","НЕ ПІДТРИМУЄТЬСЯ")
a("{}: NOT SUPPORTED","{}: НЕ ПОДДЕРЖИВАЕТСЯ","{}: НЕ ПІДТРИМУЄТЬСЯ"); a("{}: AUTO-OFF","{}: АВТО-ВЫКЛ","{}: АВТО-ВИМК")
a("{}: NEEDS RES<100","{}: НУЖНО РАЗР. <100","{}: ПОТРІБНА РОЗД. <100"); a("{} (NOT SUPPORTED)","{} (НЕ ПОДДЕРЖИВАЕТСЯ)","{} (НЕ ПІДТРИМУЄТЬСЯ)")
a("Turn motion blur on first.","Сначала включите размытие движения.","Спочатку увімкніть розмиття руху."); a("Movement blur needs Vulkan.","Размытию при ходьбе нужен Vulkan.","Розмиттю при ході потрібен Vulkan.")
a("Pre-rotation is a Vulkan setting.","Предповорот — настройка Vulkan.","Попередній поворот — налаштування Vulkan."); a("Not available right now.","Сейчас недоступно.","Зараз недоступно.")
a("Restart the app to apply pre-rotation.","Перезапустите приложение, чтобы применить предповорот.","Перезапустіть застосунок, щоб застосувати попередній поворот.")
a("Restart the app to apply the graphics API.","Перезапустите приложение, чтобы применить графический API.","Перезапустіть застосунок, щоб застосувати графічний API.")

# ---------------- main / pause menus ----------------
a("MAIN MENU","ГЛАВНОЕ МЕНЮ","ГОЛОВНЕ МЕНЮ"); a("SOLO","ОДИНОЧНАЯ ИГРА","ОДИНОЧНА ГРА"); a("COOPERATIVE","КООПЕРАТИВ","КООПЕРАТИВ")
a("CONFIGURATION","НАСТРОЙКИ","НАЛАШТУВАННЯ"); a("CHARACTER BIOS","БИОГРАФИИ ПЕРСОНАЖЕЙ","БІОГРАФІЇ ПЕРСОНАЖІВ"); a("CREDITS","АВТОРЫ","АВТОРИ")
a("QUIT GAME","ВЫЙТИ ИЗ ИГРЫ","ВИЙТИ З ГРИ"); a("QUIT GAME?","ВЫЙТИ ИЗ ИГРЫ?","ВИЙТИ З ГРИ?")
a("Are you sure you want to quit? You will lose any progress that you have made.","Вы уверены, что хотите выйти? Весь прогресс будет потерян.","Ви впевнені, що хочете вийти? Увесь прогрес буде втрачено.")
a("GET ME OUTTA HERE!","ВЫТАЩИТЕ МЕНЯ ОТСЮДА!","ВИТЯГНІТЬ МЕНЕ ЗВІДСИ!"); a("I WILL PERSEVERE","Я НЕ СДАМСЯ","Я НЕ ЗДАМСЯ")
a("LAN HOST  {}","LAN-ХОСТ  {}","LAN-ХОСТ  {}"); a("CONNECTED TO A LAN HOST","ПОДКЛЮЧЕНО К LAN-ХОСТУ","ПІДКЛЮЧЕНО ДО LAN-ХОСТА")
a("PAUSED","ПАУЗА","ПАУЗА"); a("RESUME CARNAGE","ПРОДОЛЖИТЬ БОЙНЮ","ПРОДОВЖИТИ БОЙНЮ"); a("RESTART LEVEL","ПЕРЕЗАПУСТИТЬ УРОВЕНЬ","ПЕРЕЗАПУСТИТИ РІВЕНЬ")
a("OPTIONS","ПАРАМЕТРЫ","ПАРАМЕТРИ"); a("LEAVE LAN GAME","ПОКИНУТЬ LAN-ИГРУ","ПОКИНУТИ LAN-ГРУ"); a("END GAME","ЗАКОНЧИТЬ ИГРУ","ЗАВЕРШИТИ ГРУ")
a("RESTART LEVEL?","ПЕРЕЗАПУСТИТЬ УРОВЕНЬ?","ПЕРЕЗАПУСТИТИ РІВЕНЬ?")
a("Are you sure you want to restart? You will lose any progress that you have made.","Вы уверены, что хотите перезапустить? Весь прогресс будет потерян.","Ви впевнені, що хочете перезапустити? Увесь прогрес буде втрачено.")
a("RESTART","ПЕРЕЗАПУСК","ПЕРЕЗАПУСК"); a("CANCEL","ОТМЕНА","СКАСУВАТИ"); a("END GAME?","ЗАКОНЧИТЬ ИГРУ?","ЗАВЕРШИТИ ГРУ?")
a("Are you sure you want to end the game and return to the main menu?","Вы уверены, что хотите закончить игру и вернуться в главное меню?","Ви впевнені, що хочете завершити гру та повернутися в головне меню?")
a("LEAVE LAN GAME?","ПОКИНУТЬ LAN-ИГРУ?","ПОКИНУТИ LAN-ГРУ?")
a("Are you sure you want to leave the game and return to the main menu?","Вы уверены, что хотите покинуть игру и вернуться в главное меню?","Ви впевнені, що хочете покинути гру та повернутися в головне меню?")
a("LEAVE","ПОКИНУТЬ","ПОКИНУТИ"); a("STAY","ОСТАТЬСЯ","ЗАЛИШИТИСЬ"); a("BACK","НАЗАД","НАЗАД")

# ---------------- maps / game setup ----------------
a("NZ:P BETA","NZ:P БЕТА","NZ:P БЕТА"); a("WORLD AT WAR","WORLD AT WAR","WORLD AT WAR"); a("NZ:P ORIGINAL","NZ:P ОРИГИНАЛ","NZ:P ОРИГІНАЛ"); a("BLACK OPS DS","BLACK OPS DS","BLACK OPS DS"); a("USERMAP","ПОЛЬЗОВ. КАРТА","КОРИСТ. МАПА")
a("STOCK MAPS","СТАНДАРТНЫЕ КАРТЫ","СТАНДАРТНІ МАПИ"); a("USER MAPS","КАРТЫ ИГРОКОВ","МАПИ ГРАВЦІВ"); a("RANDOM","СЛУЧАЙНАЯ","ВИПАДКОВА")
a("STOCK","СТАНДАРТ","СТАНДАРТ"); a("USER","ИГРОК","ГРАВЕЦЬ")
a("SOLO: PICK A MAP","ОДИНОЧНАЯ: ВЫБЕРИТЕ КАРТУ","ОДИНОЧНА: ОБЕРІТЬ МАПУ"); a("CO-OP: PICK A MAP","КООП: ВЫБЕРИТЕ КАРТУ","КООП: ОБЕРІТЬ МАПУ"); a("SELECT MAP","ВЫБЕРИТЕ КАРТУ","ОБЕРІТЬ МАПУ")
a("No user maps found. Copy a map into the user maps folder and open this screen again.","Карты игроков не найдены. Скопируйте карту в папку пользовательских карт и откройте этот экран снова.","Мап гравців не знайдено. Скопіюйте мапу в теку користувацьких мап і відкрийте цей екран знову.")
a("MODE","РЕЖИМ","РЕЖИМ"); a("DIFFICULTY","СЛОЖНОСТЬ","СКЛАДНІСТЬ"); a("START ROUND","НАЧАЛЬНЫЙ РАУНД","ПОЧАТКОВИЙ РАУНД"); a("MAGIC","МАГИЯ","МАГІЯ")
a("HEADSHOTS ONLY","ТОЛЬКО ХЕДШОТЫ","ЛИШЕ ХЕДШОТИ"); a("FAST ROUNDS","БЫСТРЫЕ РАУНДЫ","ШВИДКІ РАУНДИ"); a("HORDE SIZE","РАЗМЕР ОРДЫ","РОЗМІР ОРДИ")
a("GAME STARTING IN..  {}","ИГРА НАЧНЁТСЯ ЧЕРЕЗ..  {}","ГРА ПОЧНЕТЬСЯ ЧЕРЕЗ..  {}"); a("PRE-GAME","ПЕРЕД ИГРОЙ","ПЕРЕД ГРОЮ")
a("CREATE LAN GAME","СОЗДАТЬ LAN-ИГРУ","СТВОРИТИ LAN-ГРУ"); a("START GAME","НАЧАТЬ ИГРУ","ПОЧАТИ ГРУ"); a("OPEN LAN LOBBY","ОТКРЫТЬ LAN-ЛОББИ","ВІДКРИТИ LAN-ЛОБІ"); a("GAME SETTINGS","НАСТРОЙКИ ИГРЫ","НАЛАШТУВАННЯ ГРИ")
a("CLASSIC","КЛАССИКА","КЛАСИКА"); a("GUN GAME","ГАН ГЕЙМ","ГАН ГЕЙМ"); a("HARDCORE","ХАРДКОР","ХАРДКОР"); a("WILD WEST","ДИКИЙ ЗАПАД","ДИКИЙ ЗАХІД"); a("STICKS & STONES","ПАЛКИ И КАМНИ","ПАЛИЦІ ТА КАМЕНІ"); a("FEVER","ЛИХОРАДКА","ГАРЯЧКА")
a("NORMAL","ОБЫЧНАЯ","ЗВИЧАЙНА"); a("EASY","ЛЁГКАЯ","ЛЕГКА"); a("HARD","СЛОЖНАЯ","СКЛАДНА"); a("NIGHTMARE","КОШМАР","КОШМАР")
a("GAME MODE","РЕЖИМ ИГРЫ","РЕЖИМ ГРИ")
a("CLASSIC: the standard game. GUN GAME: every kill upgrades your weapon. HARDCORE: more damage, no regeneration. WILD WEST: cowboy weapons only. STICKS & STONES: melee and throwables. FEVER: constant frenzy.",
  "КЛАССИКА: обычная игра. ГАН ГЕЙМ: каждое убийство улучшает оружие. ХАРДКОР: больше урона, без регенерации. ДИКИЙ ЗАПАД: только ковбойское оружие. ПАЛКИ И КАМНИ: ближний бой и метательное. ЛИХОРАДКА: постоянное безумие.",
  "КЛАСИКА: звичайна гра. ГАН ГЕЙМ: кожне вбивство покращує зброю. ХАРДКОР: більше шкоди, без регенерації. ДИКИЙ ЗАХІД: лише ковбойська зброя. ПАЛИЦІ ТА КАМЕНІ: ближній бій і метальне. ГАРЯЧКА: постійне безумство.")
a("How hard the zombies hit and how fast they come.","Насколько сильно бьют зомби и как быстро они приходят.","Наскільки сильно б'ють зомбі та як швидко вони приходять.")
a("The round the match begins with.","Раунд, с которого начинается матч.","Раунд, з якого починається матч.")
a("Perks, power-ups and the mystery box.","Перки, бонусы и загадочный ящик.","Перки, бонуси та загадкова скриня.")
a("Only headshots hurt zombies.","Зомби получают урон только от выстрелов в голову.","Зомбі отримують шкоду лише від пострілів у голову.")
a("Rounds with fewer, faster zombies.","Раунды с меньшим числом более быстрых зомби.","Раунди з меншою кількістю швидших зомбі.")
a("The most zombies alive at the same time.","Максимум зомби, живых одновременно.","Максимум зомбі, живих одночасно.")

# ---------------- LAN ----------------
a("NO LOCAL NETWORK","НЕТ ЛОКАЛЬНОЙ СЕТИ","НЕМАЄ ЛОКАЛЬНОЇ МЕРЕЖІ"); a("PLAYER NAME","ИМЯ ИГРОКА","ІМ'Я ГРАВЦЯ"); a("THIS PHONE","ЭТОТ ТЕЛЕФОН","ЦЕЙ ТЕЛЕФОН")
a("FIND LAN GAMES","НАЙТИ LAN-ИГРЫ","ЗНАЙТИ LAN-ГРИ"); a("CONNECT BY IP","ПОДКЛЮЧИТЬСЯ ПО IP","ПІДКЛЮЧИТИСЯ ЗА IP"); a("PLAYER NICK","НИК ИГРОКА","НІКНЕЙМ ГРАВЦЯ"); a("SERVER NAME","ИМЯ СЕРВЕРА","НАЗВА СЕРВЕРА")
a("The name other phones see when they search for games.","Имя, которое видят другие телефоны при поиске игр.","Назва, яку бачать інші телефони під час пошуку ігор.")
a("Your name in the game (up to 15 characters).","Ваше имя в игре (до 15 символов).","Ваше ім'я в грі (до 15 символів).")
a("MAX PLAYERS","МАКС. ИГРОКОВ","МАКС. ГРАВЦІВ"); a("How many players, you included, can be in the game.","Сколько игроков, включая вас, может быть в игре.","Скільки гравців, включно з вами, може бути в грі.")
a("{} PLAYERS","{} ИГРОКА","{} ГРАВЦІ")
for _n in range(5, 11):  # 5..10: genitive plural ("5 ИГРОКОВ"); the generic entry above only fits 2..4
    a("%d PLAYERS" % _n, "%d ИГРОКОВ" % _n, "%d ГРАВЦІВ" % _n)
a("WAITING FOR THE HOST TO START THE MATCH...","ОЖИДАНИЕ НАЧАЛА МАТЧА ХОСТОМ...","ОЧІКУВАННЯ ПОЧАТКУ МАТЧУ ВІД ХОСТА...")
a("Host: {}","Хост: {}","Хост: {}"); a("Players: {} / {}","Игроков: {} / {}","Гравців: {} / {}")
a("Map {}, {}. Tap to join.","Карта {}, {}. Нажмите, чтобы войти.","Мапа {}, {}. Натисніть, щоб увійти.")
a("Another game version: both phones need the same build.","Другая версия игры: на обоих телефонах нужна одна сборка.","Інша версія гри: на обох телефонах потрібна одна збірка.")
a("Searching the local network...","Поиск в локальной сети...","Пошук у локальній мережі...")
a("Join the host's Wi-Fi network or hotspot first, then search again.","Сначала подключитесь к Wi-Fi или точке доступа хоста, затем повторите поиск.","Спочатку підключіться до Wi-Fi або точки доступу хоста, потім повторіть пошук.")
a("No compatible games found. The host must have opened a lobby on the same network.","Совместимые игры не найдены. Хост должен открыть лобби в той же сети.","Сумісних ігор не знайдено. Хост має відкрити лобі в тій самій мережі.")
a("REFRESH","ОБНОВИТЬ","ОНОВИТИ"); a("Others: FIND LAN GAMES, or CONNECT BY IP with this address.","Остальные: НАЙТИ LAN-ИГРЫ или ПОДКЛЮЧИТЬСЯ ПО IP с этим адресом.","Інші: ЗНАЙТИ LAN-ГРИ або ПІДКЛЮЧИТИСЯ ЗА IP з цією адресою.")
a("MAP","КАРТА","МАПА"); a("READY","ГОТОВ","ГОТОВИЙ"); a("LOADING","ЗАГРУЗКА","ЗАВАНТАЖЕННЯ"); a("LAN LOBBY","LAN-ЛОББИ","LAN-ЛОБІ"); a("START MATCH","НАЧАТЬ МАТЧ","ПОЧАТИ МАТЧ")
a("CLOSE SERVER","ЗАКРЫТЬ СЕРВЕР","ЗАКРИТИ СЕРВЕР"); a("CLOSE SERVER?","ЗАКРЫТЬ СЕРВЕР?","ЗАКРИТИ СЕРВЕР?")
a("Every connected player is disconnected and the LAN game ends.","Все подключённые игроки будут отключены, LAN-игра завершится.","Усіх підключених гравців буде відключено, LAN-гра завершиться.")
a("CLOSE","ЗАКРЫТЬ","ЗАКРИТИ"); a("KEEP OPEN","ОСТАВИТЬ ОТКРЫТЫМ","ЗАЛИШИТИ ВІДКРИТИМ"); a("A PLAYER IS STILL LOADING","ИГРОК ЕЩЁ ЗАГРУЖАЕТСЯ","ГРАВЕЦЬ ЩЕ ЗАВАНТАЖУЄТЬСЯ")

# ---------------- key bindings ----------------
a("JUMP","ПРЫЖОК","СТРИБОК"); a("SPRINT","СПРИНТ","СПРИНТ"); a("CHANGE STANCE","СМЕНА СТОЙКИ","ЗМІНА СТІЙКИ"); a("SWAP WEAPON","СМЕНА ОРУЖИЯ","ЗМІНА ЗБРОЇ")
a("INTERACT","ДЕЙСТВИЕ","ДІЯ"); a("RELOAD","ПЕРЕЗАРЯДКА","ПЕРЕЗАРЯДКА"); a("MELEE","БЛИЖНИЙ БОЙ","БЛИЖНІЙ БІЙ"); a("SHOOT WEAPON","СТРЕЛЬБА","СТРІЛЬБА")
a("AIM DOWN SIGHTS","ПРИЦЕЛИВАНИЕ","ПРИЦІЛЮВАННЯ"); a("PRIMARY GRENADE","ОСНОВНАЯ ГРАНАТА","ОСНОВНА ГРАНАТА"); a("SECONDARY GRENADE","ДОП. ГРАНАТА","ДОД. ГРАНАТА"); a("WEAPONS","ОРУЖИЕ","ЗБРОЯ")
a("Tap, then press a key or controller button.","Нажмите, затем нажмите клавишу или кнопку геймпада.","Натисніть, потім натисніть клавішу або кнопку геймпада.")
a("Press the key or button for {}. Back cancels.","Нажмите клавишу или кнопку для «{}». «Назад» — отмена.","Натисніть клавішу або кнопку для «{}». «Назад» — скасування.")
a("PRESS A KEY","НАЖМИТЕ КЛАВИШУ","НАТИСНІТЬ КЛАВІШУ"); a("UNBIND","СБРОСИТЬ","СКИНУТИ"); a("UNBOUND","НЕ НАЗНАЧЕНО","НЕ ПРИЗНАЧЕНО")

# ---------------- HUD ----------------
a("USE","ДЕЙСТВИЕ","ДІЯ"); a("[Cost: {}]","[Цена: {}]","[Ціна: {}]"); a("Press {} to {}","Нажмите {}, чтобы {}","Натисніть {}, щоб {}"); a("Press ","Нажмите ","Натисніть ")
a("WAYPOINT MODE","РЕЖИМ ПУТЕВЫХ ТОЧЕК","РЕЖИМ ШЛЯХОВИХ ТОЧОК"); a("Create/Tweak Zombie AI Paths","Создание и правка путей ИИ зомби","Створення та правка шляхів ШІ зомбі")
a("Create a Waypoint","Создать точку","Створити точку"); a("Select a Waypoint","Выбрать точку","Обрати точку"); a("Link a Waypoint","Связать точку","Зв'язати точку"); a("Remove a Waypoint","Удалить точку","Видалити точку")
a("Move selected Waypoint Here","Переместить выбранную точку сюда","Перемістити обрану точку сюди"); a("Create a Special Waypoint","Создать особую точку","Створити особливу точку")
a("Load Waypoints","Загрузить точки","Завантажити точки"); a("Save Waypoints","Сохранить точки","Зберегти точки")
a("Score","Счёт","Рахунок"); a("Kills","Убийства","Вбивства"); a("Downs","Падения","Падіння"); a("Revives","Подъёмы","Підйоми"); a("Headshots","Хедшоты","Хедшоти"); a("PTS","ОЧК.","ОЧК.")
a("GAME OVER","ИГРА ОКОНЧЕНА","ГРУ ЗАВЕРШЕНО")
a("You Survived {} Rounds","Вы пережили раундов: {}","Ви пережили раундів: {}"); a("You Survived {} Round","Вы пережили раундов: {}","Ви пережили раундів: {}")
a("Cycle all Weapons to WIN!","Пройдите всё оружие, чтобы ПОБЕДИТЬ!","Пройдіть усю зброю, щоб ПЕРЕМОГТИ!"); a("Ballistic Knife FTW!","Баллистический нож рулит!","Балістичний ніж рулить!")
a("It's a stand-off!","Ничья!","Нічия!"); a("Round","Раунд","Раунд"); a("Reviving...","Подъём...","Підйом..."); a("LOW AMMO","МАЛО ПАТРОНОВ","МАЛО ПАТРОНІВ"); a("Reload","Перезарядка","Перезарядка"); a("NO AMMO","НЕТ ПАТРОНОВ","НЕМАЄ ПАТРОНІВ")
a("Double-tap  {}  then press  {}","Дважды нажмите  {}  затем нажмите  {}","Двічі натисніть  {}  потім натисніть  {}"); a("to place a Bouncing Betty","чтобы поставить прыгающую мину","щоб поставити стрибаючу міну")
a("You've passed all weapons!","Вы прошли всё оружие!","Ви пройшли всю зброю!"); a("The Winner can choose to End the Game","Победитель может завершить игру","Переможець може завершити гру")
a("[{}] Score until next Weapon","[{}] очков до следующего оружия","[{}] очок до наступної зброї")
a("to skip","чтобы пропустить","щоб пропустити"); a(" to skip"," чтобы пропустить"," щоб пропустити"); a("GRIEF","ГРИФ","ГРИФ")

# ---------------- loading tips ----------------
a("Now with Font Kerning.","Теперь с кернингом шрифта.","Тепер із кернінгом шрифту.")
a("Quick Revive will resurrect you in Solo.","Quick Revive воскресит вас в одиночной игре.","Quick Revive воскресить вас в одиночній грі.")
a("Use Quick Revive to revive faster in Co-Op!","Используйте Quick Revive, чтобы быстрее поднимать в кооперативе!","Використовуйте Quick Revive, щоб швидше піднімати в кооперативі!")
a("Jugger-Nog increases your health.","Jugger-Nog увеличивает ваше здоровье.","Jugger-Nog збільшує ваше здоров'я.")
a("Speed Cola increases Reload speed.","Speed Cola ускоряет перезарядку.","Speed Cola прискорює перезарядку.")
a("Speed Cola allows faster Barricade building","Speed Cola ускоряет починку баррикад","Speed Cola прискорює ремонт барикад")
a("Double Tap will improve Rate of Fire.","Double Tap повышает скорострельность.","Double Tap підвищує скорострільність.")
a("Stamin-Up increases your Move Speed.","Stamin-Up увеличивает скорость передвижения.","Stamin-Up збільшує швидкість пересування.")
a("Stamin-Up allows you to Sprint longer.","Stamin-Up позволяет бежать дольше.","Stamin-Up дозволяє бігти довше.")
a("PhD Flopper grants explosive immunity.","PhD Flopper даёт иммунитет к взрывам.","PhD Flopper дає імунітет до вибухів.")
a("Dive-to-prone with PhD to cause PAIN!","Нырок в лёжа с PhD причинит БОЛЬ!","Пірнання в лежачи з PhD завдасть БОЛЮ!")
a("Deadshot Daiquiri improves your accuracy.","Deadshot Daiquiri улучшает вашу точность.","Deadshot Daiquiri покращує вашу точність.")
a("Deadshot Daiquiri removes sniper scope sway.","Deadshot Daiquiri убирает раскачку снайперского прицела.","Deadshot Daiquiri прибирає розгойдування снайперського прицілу.")
a("Deadshot Daiquiri increases weapon accuracy.","Deadshot Daiquiri повышает точность оружия.","Deadshot Daiquiri підвищує точність зброї.")
a("Carry three weapons with Mule Kick!","Носите три оружия с Mule Kick!","Носіть три зброї з Mule Kick!")
a("Removed Herobrine.","Херобрин удалён.","Хіробрина видалено.")
a("Pack-A-Punch the Kar98k to get to round 500!","Прокачайте Kar98k в Pack-A-Punch и доберитесь до 500 раунда!","Прокачайте Kar98k у Pack-A-Punch і дійдіть до 500 раунду!")
a("NZ:P is on too many platforms to keep count of.","NZ:P на слишком многих платформах, чтобы вести счёт.","NZ:P на надто багатьох платформах, щоб вести лік.")
a("Dive on top of your friends to win!","Ныряйте на друзей, чтобы победить!","Пірнайте на друзів, щоб перемогти!")
a("Open Source!","Открытый исходный код!","Відкритий вихідний код!")
a("Max Ammo doesn't refill your mag, so RELOAD!","Max Ammo не пополняет магазин, так что ПЕРЕЗАРЯЖАЙТЕСЬ!","Max Ammo не поповнює магазин, тож ПЕРЕЗАРЯДЖАЙТЕСЬ!")
a("KA-BOOM!","БА-БАХ!","БА-БАХ!")
a("NZ:P has been in development since 2009.","NZ:P разрабатывается с 2009 года.","NZ:P розробляється з 2009 року.")
a("Hold a crawler and hunt for secrets.","Держите ползуна и ищите секреты.","Тримайте повзуна та шукайте секрети.")
a("Also try FreeCS by eukara!","Попробуйте также FreeCS от eukara!","Спробуйте також FreeCS від eukara!")
a("Also try FreeHL by eukara!","Попробуйте также FreeHL от eukara!","Спробуйте також FreeHL від eukara!")
a("FTE is a pretty awesome Quake sourceport","FTE — довольно классный сорспорт Quake","FTE — досить класний сорспорт Quake")
a("Powered by VRIL-YA technology.","На технологии VRIL-YA.","На технології VRIL-YA.")
a("Also try LibreQuad.","Попробуйте также LibreQuad.","Спробуйте також LibreQuad.")
a("Support the Internet Archive!","Поддержите Internet Archive!","Підтримайте Internet Archive!")
a("Don't write your menus in CSQC, trust me!","Не пишите меню на CSQC, поверьте мне!","Не пишіть меню на CSQC, повірте мені!")
a("Down with all that's good and clean...","Долой всё хорошее и чистое...","Геть усе добре та чисте...")
a("As seen on GamingOnLinux!","Как показано на GamingOnLinux!","Як показано на GamingOnLinux!")
a("Use the Zap-O-Matic if you need to revive in a pinch.","Используйте Zap-O-Matic, если нужно срочно поднять напарника.","Використовуйте Zap-O-Matic, якщо потрібно терміново підняти напарника.")
a("Don't try to statically link OpenSSL in MinGW!","Не пытайтесь статически линковать OpenSSL в MinGW!","Не намагайтеся статично лінкувати OpenSSL у MinGW!")
a("As seen on YouTube!","Как показано на YouTube!","Як показано на YouTube!")
a("Now with less bugs!","Теперь с меньшим числом багов!","Тепер із меншою кількістю багів!")
a("Free software!","Свободное ПО!","Вільне ПЗ!")

# The game font has only ASCII punctuation (plus the Cyrillic letters of i18n_font.h), so typographic marks are flattened.
FLATTEN = {"\u2014": "-", "\u2013": "-", "\u00ab": '"', "\u00bb": '"', "\u201c": '"', "\u201d": '"', "\u2019": "'", "\u2026": "..."}
def flat(text):
    for k, v in FLATTEN.items(): text = text.replace(k, v)
    return text

def write(outdir):
    for idx, code in ((1, "ru"), (2, "uk")):
        seen = {}
        for row in E: seen[row[0].lower()] = row   # a later duplicate wins, as in the engine
        with open(os.path.join(outdir, code + ".txt"), "w", encoding="utf-8", newline="\n") as f:
            f.write("# NZPortable interface texts (%s). Format: English<TAB>translation. '{}' matches any text.\n" % code)
            f.write("# Generated by scripts/lang_catalog.py - edit that file, then run it.\n")
            for row in E:
                if seen[row[0].lower()] is row:
                    assert "\t" not in row[0] and "\t" not in row[idx]
                    f.write(row[0] + "\t" + flat(row[idx]) + "\n")
    print("entries:", len({r[0].lower() for r in E}))

if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    write(os.path.join(here, "..", "android", "app", "src", "main", "assets", "lang"))

# Third Age Access

Мод, который делает The Lord of the Rings: The Third Age (PlayStation 2) доступной для незрячих игроков: игра идёт в эмуляторе PCSX2 и говорит через экранный диктор.

English below.

## Что это

- Third Age Access подключается к игре в эмуляторе PCSX2 и озвучивает её через ваш экранный диктор с помощью библиотеки Prism. Проверено с NVDA.
- Мод говорит по-русски. Тексты самой игры звучат по-английски: американское издание игры только на английском.
- Это ранняя тестовая версия. Незрячим игроком пройдены главы в Эрегионе (до перевала Карадрас). Дальнейшие главы проверены на тестовой копии: Хельмова Падь (штурм начинается и проходится), Осгилиат и начало Минас-Тирита. Пожалуйста, сообщайте о проблемах во вкладке Issues.

## Что уже умеет

- Читает меню: главное меню, карты памяти и сохранения, меню Start со всеми вкладками (характеристики, снаряжение, умения, задания), повышение уровня, сообщения, подсказки и вопросы с вариантами ответа.
- Бой: начало боя со списком врагов и союзников, чей ход, выбор действия и цели со здоровьем, урон и лечение, поверженные враги, подкрепления, трофеи и опыт после боя.
- Задания: выполненное задание объявляется.
- Сканер: что вокруг, с расстоянием, по категориям (сундуки и тайники, точки сохранения, задания, сюжет, переходы).
- Delete: куда идти сейчас по заданию, и герой идёт туда сам. Ходьба к любому объекту из сканера. Мод знает полные карты всех уровней, с этажами, лестницами и дверями.
- Подсказки не раскрывают сюжет: только куда идти и что делать сейчас.

## Что нужно

- Windows 10 или 11, 64-бит. Экранный диктор (NVDA рекомендуется).
- Образ диска The Lord of the Rings: The Third Age, американское издание (SLUS-21027), обычно файл .iso. Европейское и другие издания не подходят: мод на них молчит.
- Свой BIOS приставки PlayStation 2. Он принадлежит Sony, поэтому его нет ни в эмуляторе от разработчиков, ни в нашем установщике. Если PCSX2 у вас уже запускает игры, BIOS у вас есть. Где его найти, написано в README.txt в архиве релиза, раздел «Где найти BIOS».
- Ваш собственный эмулятор не нужен: установщик ставит свою копию PCSX2 2.8.2 с настройками для мода.

## Установка

1. В разделе Releases справа на странице скачайте архив ThirdAgeAccess с номером версии, например ThirdAgeAccess-0.1.1.zip, и распакуйте его. Внутри установщик и README.txt.
2. Запустите ThirdAgeAccess-Setup с номером версии. Windows может предупредить, что издатель неизвестен: у установщика нет платной цифровой подписи. Тогда нажмите «Подробнее», затем «Выполнить в любом случае». Права администратора не нужны.
3. Установщик задаёт вопросы в обычных окнах с кнопками «Да» и «Нет». Он:
   - ставит отдельную копию PCSX2 с модом, по умолчанию в C:\Games\ThirdAgeAccess; ваш собственный PCSX2 и его сохранения не трогаются;
   - находит ваш BIOS в обычных местах или просит показать папку с ним;
   - просит выбрать образ диска и проверяет, что это американское издание;
   - создаёт на рабочем столе ярлык «Третья эпоха (доступность)».
4. Запустите игру этим ярлыком. При запуске вы услышите «Третья эпоха: мод доступности загружен».

Новая карта памяти не отформатирована: игра сама предложит её отформатировать, согласитесь.

Обновление: скачайте новый установщик и запустите его. На вопрос «Мод уже установлен» ответьте «Да». Сохранения не трогаются.

## Удаление

Запустите установщик ещё раз, на вопрос «Мод уже установлен» ответьте «Нет», в следующем окне ещё раз «Нет» и подтвердите. Или удалите «Third Age Access» в параметрах Windows, раздел «Приложения». Установщик спросит, удалять ли и сохранения.

## Клавиши

Игра (клавиатура; геймпад тоже работает):

- Стрелки: крестовина. W A S D: ходьба. T F G H: камера.
- K: крестик (выбор, действие). L: кружок (отмена). J: квадрат. I: треугольник.
- Enter: Start. Backspace: Select. Q, E: L1, R1. 1, 3: L2, R2.
- Tab: ускорение эмулятора вдвое.
- Escape и пробел во время игры не нажимайте: это меню и пауза эмулятора.

Мод:

- Page Down, Page Up: следующий и предыдущий объект рядом.
- Ctrl+Page Down, Ctrl+Page Up: категория объектов.
- Home: повторить объект и расстояние.
- End: идти к выбранному объекту; ещё раз End: остановиться.
- Delete: куда идти сейчас по заданию; герой идёт сам.
- Ctrl+Delete: отметка об ошибке для разработчиков.

## Если что-то не так

Соберите журналы в один архив и приложите его к сообщению во вкладке Issues. Два способа:

- откройте папку установки (по умолчанию C:\Games\ThirdAgeAccess) и запустите ярлык «Собрать журналы мода»;
- или запустите установщик ещё раз, на вопрос «Мод уже установлен» ответьте «Нет», а в следующем окне «Да».

На рабочем столе появится архив ThirdAgeAccess-logs с датой и временем. Имя пользователя Windows из путей убрано, сам архив никуда не отправляется. Напишите, где вы были в игре, что нажали, что услышали и чего ждали.

Известные проблемы:

- Местами герой упирается в стены при ходьбе к цели. Нажмите End, чтобы остановиться, и запустите ходьбу снова.
- Удар по нескольким врагам называет только одну цель.

## Для разработчиков

- mod\src: сам мод (access.dll), C++. Сборка: python -I tools\deploy.py --build-only (компилятор из набора порта TLOTR_TTA_Recomp).
- tools\pcsx2_host: запускатель pcsx2_host.exe (находит память игры в PCSX2 по экспортированному EEmem и вызывает мод) и обёртка xinput1_3.dll (геймпад мода).
- mod\maps: карты уровней (стены, полы, триггеры, переходы, мини-карты, пройденные маршруты).
- installer: установщик. Сборка релиза: powershell -ExecutionPolicy Bypass -File installer\make_release.ps1 -Version X (нужны Visual Studio Build Tools и 7-Zip; архив PCSX2 2.8.2 кладётся в downloads).
- NOTEBOOK.md: записная книжка проекта, все доказанные факты об игре, адреса и ловушки.

## Лицензии

Мод: MIT (LICENSE). PCSX2: GPL-3.0, исходный код https://github.com/PCSX2/pcsx2/tree/v2.8.2. Библиотека речи Prism: MPL-2.0.

---

# Third Age Access (English)

An accessibility mod that makes The Lord of the Rings: The Third Age (PlayStation 2) playable for blind players: the game runs in the PCSX2 emulator and speaks through your screen reader.

- It speaks through your screen reader with the Prism library (tested with NVDA). The mod speaks Russian; the game's own texts are English (the North American edition is English only).
- Early test version. A blind player finished the Eregion chapters; later chapters were checked on a test copy (Helm's Deep, Osgiliath, the start of Minas Tirith). Please report problems in Issues.
- It reads menus, messages and questions, battles (turns, actions, targets, damage, reinforcements, loot), completed quests; a scanner lists what is around; Delete walks the hero to the current goal over full maps of every level (floors, stairs, doors). Hints never spoil the story.

Requirements: Windows 10/11 64-bit; the North American disc image (SLUS-21027); your own PlayStation 2 BIOS (Sony's, never shipped, not even by the PCSX2 developers). Your own PCSX2 is not needed: the installer sets up its own portable PCSX2 2.8.2 copy.

Install: download ThirdAgeAccess-X.zip from Releases, run ThirdAgeAccess-Setup-X.exe and answer the message boxes (no administrator rights). It finds your BIOS or asks for its folder, asks for the disc image and checks it, and makes the desktop shortcut "Третья эпоха (доступность)". Run setup again to update, to collect the logs or to remove.

Problems: run the shortcut "Собрать журналы мода" ("Collect mod logs" on a non-Russian Windows) in the install folder, or run setup again and answer No, then Yes. It puts ThirdAgeAccess-logs-<date>.zip on the desktop, with your Windows user name taken out of the paths; nothing is sent anywhere. Attach it to a report in Issues. Known: the hero sometimes bumps into walls on the way to a target (End stops the walk, then start it again); an attack on several enemies names only one target.

Licences: the mod is MIT; PCSX2 is GPL-3.0 (source: https://github.com/PCSX2/pcsx2/tree/v2.8.2); Prism is MPL-2.0.

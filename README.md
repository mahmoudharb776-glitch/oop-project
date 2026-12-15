# Tic-Tac-Toe (X-O) - مشروع مادة Object-Oriented Programming

لعبة X-O على لوحة 3×3 في الكونسول: لاعب ضد لاعب، أو لاعب ضد الكمبيوتر بثلاث مستويات
صعوبة (Easy عشوائي، Medium يكسب أو يسد، Hard بـ Minimax). النتيجة بتتحسب عبر الجولات،
وكل إدخال غلط بيترفض برسالة واضحة من غير ما اللعبة تقف.

## المتطلبات
- كومبايلر C++20. الكورس بيستخدم clang++ (llvm-mingw على ويندوز).
- مفيش أي مكتبة خارجية.

## البناء والتشغيل

المشروع فيه واجهتين على نفس المحرّك: نسخة كوسول ونسخة نافذة ويندوز (Win32).
ابنِ واحدة منهم في المرة، ومتخلطش main.cpp مع gui_main.cpp في نفس الأمر.

الكوسول (ويندوز، نفس إعداد الكورس):
```
clang++ -std=c++20 -Wall -Wextra -pedantic -Isrc src/main.cpp src/Board.cpp src/Strategy.cpp src/HumanPlayer.cpp src/ComputerPlayer.cpp src/Game.cpp -o tictactoe.exe
.\tictactoe.exe
```

النافذة (Win32، من غير أي مكتبة خارجية):
```
clang++ -std=c++20 -mwindows -Isrc src/Board.cpp src/Strategy.cpp src/ComputerPlayer.cpp src/Game.cpp gui_main.cpp -o tictactoe_gui.exe
.\tictactoe_gui.exe
```

الكوسول على لينكس / ماك:
```
clang++ -std=c++20 -Wall -Wextra -pedantic -Isrc src/main.cpp src/Board.cpp src/Strategy.cpp src/HumanPlayer.cpp src/ComputerPlayer.cpp src/Game.cpp -o tictactoe
./tictactoe
```

## واجهة النافذة
- كل حاجة بأزرار حقيقية تحت اللوحة: **New Game**، و**Easy / Medium / Hard** (المستوى النشط
  عليه `*`)، و**Switch to PvP / Switch to Computer** للتبديل بين الوضعين، و**Reset Score**.
- كليك على أي خانة فاضية عشان تلعب. في وضع الكمبيوتر الكمبيوتر بيرد لوحده، وفي وضع
  لاعب ضد لاعب الكليك بيلعب لصاحب الدور والاتنين على نفس الجهاز.
- في وضع لاعب ضد لاعب أزرار الصعوبة بتتقفل، لأن الصعوبة مالهاش معنى من غير كمبيوتر.
- الاختصارات شغالة زي الأول: `N` جولة جديدة، `P` تبديل الوضع، `1/2/3` الصعوبة، `X/O` رمزك.
- **New Game** بتبدأ جولة جديدة والنتيجة بتفضل. تغيير الوضع أو الصعوبة أو **Reset Score**
  بيبدأوا مباراة جديدة من غير نقاط، عشان مفيش خلط بين نتايج مستويين مختلفين.
- لما حد يكسب، خط الفوز بيتلوّن ويترسم عليه خط ذهبي، والخانة اللي تحت الماوس بتتظلل.
- الرسم كله هندسي (خطين للـ X ودايرة للـ O)، فمفيش أي اعتماد على خطوط أو ترميز،
  واللوحة بتترسم على صورة في الذاكرة الأول (double buffering) فمفيش وميض.

## تشغيل الاختبارات
```
clang++ -std=c++20 -Wall -Wextra -pedantic -Isrc tests/tests.cpp src/Board.cpp src/Strategy.cpp src/HumanPlayer.cpp src/ComputerPlayer.cpp src/Game.cpp -o tests
./tests
```
لو كله تمام بيطبع: `كل الاختبارات نجحت (7 مجموعات)`. أي فشل بيوقف البرنامج على رقم السطر.

## الملفات
- `src/Board.h` و `src/Board.cpp`: اللوحة.
- `src/Player.h`: الواجهة المجردة لأي لاعب.
- `src/HumanPlayer.h/.cpp`: اللاعب البشري.
- `src/ComputerPlayer.h/.cpp`: الكمبيوتر.
- `src/Strategy.h/.cpp`: الاستراتيجيات التلاتة.
- `src/Game.h/.cpp`: المحرّك (واجهة دور بدور، النقاط، الحالة).
- `src/Errors.h`: أخطاء اللعبة.
- `src/main.cpp`: واجهة الكوسول: القائمة، عرض اللوحة، وقراءة نقلات اللاعب.
- `gui_main.cpp`: واجهة ويندوز (Win32): النافذة، الرسم، والكليك.
- `tests/tests.cpp`: الاختبارات.
- `uml/tictactoe.png`: مخطط الكلاسات، و`uml/tictactoe.puml` مصدره.
- `run.txt`: جلسة لعب كاملة متسجلة.

## الكلاسات وأي مفهوم OOP بيثبته كل واحد
- **Board**: بيملك الخلايا في `std::array` private، ومحدش يقدر يكتب فيها غير عن طريق
  `placeMark` اللي بترفض الخانة المشغولة أو الرقم الغلط. → **Encapsulation**.
- **Player** (abstract): كل اللعبة بتشوف اللاعب من خلالها بس: `chooseMove` و`name` دوال
  virtual خالصة. اللعبة مش عارفة مين بيلعب. → **Abstraction**.
- **HumanPlayer** و **ComputerPlayer**: بيرثوا من Player وينفّذوا `chooseMove` كل واحد
  بطريقته. → **Inheritance**.
- **Game**: المحرّك، بيملك `unique_ptr<Player>` للاعبين وبيكشف واجهة دور بدور
  (`newRound` و `applyMove` و `currentPlayer` و `status`)، ومفيش جواه أي cout أو cin،
  فالكوسول والـ GUI بيقودوه من غير ما يتغير. → **Separation of concerns**.
- **Polymorphism**: بيحصل لما الواجهة بتنادي `currentPlayer().chooseMove(...)`، نفس السطر
  وسلوك مختلف حسب نوع الكائن الحقيقي وقت التشغيل.
- **Strategy** و **RandomStrategy** و **BlockingStrategy** و **MinimaxStrategy**:
  Strategy pattern. تغيير صعوبة الكمبيوتر = تغيير الكائن اللي جوه ComputerPlayer، من
  غير أي تعديل في ComputerPlayer نفسه.
- **GameError** و **InvalidInputError** و **CellOccupiedError** و **InputClosedError**:
  هرمية أخطاء من `std::runtime_error`، واللعبة بتمسك `GameError` فبتتعامل مع كل الأخطاء
  بطريقة واحدة. → **Inheritance + Exception handling**.

## من الشرائح لكود المشروع
- Section 3: pointers و references و `const&` في معاملات الاستراتيجيات، والذاكرة الديناميكية
  اللي `unique_ptr` بيديرها.
- Section 4: `operator<<` للوحة، عشان `std::cout << board` تطبع الشبكة.
- Section 5 و6: class و object، constructors، encapsulation، abstraction، inheritance،
  polymorphism، والـ upcast من derived لـ base، والـ vtable اللي بتخلي النداء يروح للكلاس الصح.
- Section 7: templates من خلال `std::unique_ptr<T>` و`std::make_unique<T>` و`std::array<char, 9>`.
- Section 8: `static constexpr kSize/kCellCount`، ودوال `static` زي `winningMove` و`minimax`
  اللي مش محتاجة كائن.

## طريقة اللعب
واجهة البرنامج بالإنجليزي (الكومنتات والشرح بالعربي) عشان تشتغل على أي تيرمنال ويندوز من
غير مشاكل ترميز. اختار الوضع (1 Player vs Player، 2 Player vs Computer)، ولو كمبيوتر اختار
الصعوبة ورمزك (X بيبدأ). اكتب رقم الخانة من 1 لـ 9 زي ما هي معروضة على اللوحة، وبعد كل
جولة بيتسألك "Play another round? (y/n)"، والنتيجة بتتجمع لحد ما تخرج.

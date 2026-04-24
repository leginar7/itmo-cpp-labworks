## IsNotCommand

- **static bool IsNotCommand(char\* argv_i)** — статическая функция, проверяющая, является ли переданный аргумент командной строки не командой. Возвращает `true`, если аргумент не соответствует известным флагам, иначе `false`.

---

### Построчное объяснение

- **if(strcmp(argv_i, "-c") != 0 && strcmp(argv_i, "-f") != 0 && strcmp(argv_i, "-l") != 0 && strcmp(argv_i, "-a") != 0 &&**  
  **strcmp(argv_i, "-d") != 0 && strcmp(argv_i, "-A") != 0 && strcmp(argv_i, "-x") != 0 && strcmp(argv_i, "--create") != 0 &&**  
  **strncmp(argv_i, "--file=", 7) != 0 && strcmp(argv_i, "--list") != 0 && strcmp(argv_i, "--append") != 0 && strcmp(argv_i, "--delete") != 0 &&**  
  **strcmp(argv_i, "--concatenate") != 0 && strcmp(argv_i, "--extract") != 0) {**  
  Проверяет, что аргумент `argv_i` **не совпадает ни с одной известной короткой или длинной командой**.  
  - `strcmp` — сравнивает строки полностью.  
  - `strncmp(argv_i, "--file=", 7)` — проверяет, начинается ли аргумент с префикса `--file=`.

    - **return true;**  
      Если аргумент не соответствует ни одной команде, возвращаем `true`.

    **} else {**  
  Если аргумент совпадает с любой из известных команд:

    - **return false;**  
      Возвращаем `false`.

    **}** — конец блока `if/else`.

---

### Итог
Функция `IsNotCommand` используется для фильтрации аргументов командной строки, определяя, является ли данный аргумент **не командой**, например, это может быть имя файла или другой параметр.

---
---
---
---
---
---
---
---
---
---
---

## HammingParser::Parser

- **CommandLineCommands HammingParser::Parser(int argc, char\* argv[])** — метод класса `HammingParser`, который парсит аргументы командной строки и возвращает структуру `CommandLineCommands`, содержащую флаги и параметры, введённые пользователем.

---

### Построчное объяснение

- **CommandLineCommands command_line = {};**  
  Создаётся пустая структура для хранения результатов парсинга.

- **for (int i = 1; i < argc; ++i) {**  
  Цикл по всем аргументам командной строки, начиная с `argv[1]` (так как `argv[0]` — имя программы).

    - **const char\* a = argv[i];**  
      Локальная переменная для текущего аргумента.

---

#### Обработка команд

- **if (strcmp(a, "-c") == 0 || strcmp(a, "--create") == 0) {**  
  Если указан флаг создания архива.

    - **command_line.create = true;**  
      Устанавливаем флаг `create`.

    **} else if (strncmp(a, "--file=", 7) == 0) {**  
  Если аргумент начинается с `--file=`.

    - **command_line.name = std::string(a + 7);**  
      Сохраняем имя архива, беря строку после `--file=`.

    **} else if (strcmp(a, "-f") == 0) {**  
  Короткий флаг `-f` для имени архива.

    - **if (i + 1 >= argc) throw std::runtime_error("-f requires an argument");**  
      Проверка: следующий аргумент существует.

    - **command_line.name = argv[++i];**  
      Сохраняем имя архива и переходим к следующему аргументу.

    **} else if (strcmp(a, "-l") == 0 || strcmp(a, "--list") == 0) {**  
  Флаг для вывода списка файлов.

    - **command_line.list = true;**

    **} else if (strcmp(a, "-a") == 0 || strcmp(a, "--append") == 0) {**  
  Флаг добавления файла в архив.

    - **if (i + 1 >= argc) throw std::runtime_error("-a/--append requires an argument");**  
      Проверка наличия следующего аргумента.

    - **command_line.append = argv[++i];**

    **} else if (strcmp(a, "-d") == 0 || strcmp(a, "--delete") == 0) {**  
  Флаг удаления файла.

    - **if (i + 1 >= argc) throw std::runtime_error("-d/--delete requires an argument");**

    - **command_line.to_delete = argv[++i];**

    **} else if (strcmp(a, "-A") == 0 || strcmp(a, "--concatenate") == 0) {**  
  Флаг слияния двух архивов.

    - **if (i + 2 >= argc) throw std::runtime_error("-A/--concatenate requires two arguments");**  
      Проверка наличия двух следующих аргументов.

    - **command_line.to_merge1 = argv[++i];**  
      Сохраняем имя первого архива.

    - **command_line.to_merge2 = argv[++i];**  
      Сохраняем имя второго архива.

    **} else if (strcmp(a, "-x") == 0 || strcmp(a, "--extract") == 0) {**  
  Флаг извлечения файлов.

    - **command_line.extract_flag = true;**  
      Устанавливаем флаг извлечения.

    - **int j = i + 1;**  
      Индекс для перебора последующих аргументов.

    - **for (; j < argc && IsNotCommand(argv[j]); ++j) {**  
      Цикл по всем аргументам после `-x`/`--extract`, которые не являются командами.

        - **command_line.to_extract.push_back(argv[j]);**  
          Добавляем имя файла в список извлекаемых файлов.

        **}** — конец цикла `for`.

    - **i = j - 1;**  
      Обновляем индекс внешнего цикла, чтобы пропустить уже обработанные имена файлов.

    **} else {**  
  Если аргумент не распознан как команда:

    - **command_line.just_files.push_back(argv[i]);**  
      Добавляем его в список "просто файлов".

    **}** — конец блока `if/else` по типам команд.

**}** — конец внешнего цикла `for`.

- **return command_line;**  
  Возвращаем структуру `CommandLineCommands` с флагами и параметрами пользователя.

---

### Итог
Метод `Parser` обрабатывает аргументы командной строки, выделяет флаги команд (`create`, `append`, `delete`, `extract`, `list`, `concatenate`) и параметры файлов, возвращая полностью заполненную структуру `CommandLineCommands` для дальнейшей работы программы.

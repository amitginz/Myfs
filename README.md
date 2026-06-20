# MyFS - Filesystem Simulator

## מטרת הפרויקט
לממש מערכת קבצים פשוטה של מערכת הפעלה בסביבת לינוקס, בסביבת userspace על גבי סימולטור Block Device.
הפרויקט כולל שלוש שכבות: Block Device, Filesystem, ו-VFS.

## איך לקמפל ולהריץ
```bash
cmake -S . -B build
cmake --build build
./build/myfs /tmp/myfile
```

### דוגמת שימוש
```
myfs$ touch file_a
myfs$ edit file_a
Enter new file content
Hello World
myfs$ ls
file_a      12
myfs$ cat file_a
Hello World
myfs$ mkdir docs
myfs$ ls
file_a      12
docs/      0
myfs$ touch docs/notes
myfs$ ls docs
notes      0
myfs$ exit
```

## קבצים שמומשו

- **myfs.h** — הגדרת ה-struct `file_description` והצהרות פונקציות שכבת ה-Filesystem
- **myfs.cpp** — מימוש שכבת ה-Filesystem: `format`, `create_file`, `get_content`, `set_content`, `list_dir`, `remove_file`, `make_dir`, `remove_dir`, `move`
- **vfs.cpp** — מימוש שכבת ה-VFS: לולאת פקודות ומיפוי פקודות משתמש לפונקציות MyFs

## איך נשמר המידע בזיכרון

המידע נשמר בקובץ בינארי (block device) בגודל 1MB.

### מבנה הדיסק

```
Bytes 0-4:      Header (magic "MYFS" + version byte)
Bytes 5-5604:   File table - 100 entries x 56 bytes each
Bytes 5605-1MB: Data area - file contents
```

### מבנה כל רשומה (56 bytes)
```
- name[42]    : שם/נתיב הקובץ/תיקייה (null-terminated, עד 41 תווים)
                שם בסיסי מוגבל ל-20 תווים; נתיב מלא (dirname/filename) עד 41 תווים
- padding[2]  : יישור ל-4 bytes
- size[4]     : גודל התוכן בבתים (uint32_t)
- location[4] : offset של התוכן באזור הנתונים (uint32_t)
- d[1]        : סימון תיקייה (1 = תיקייה, 0 = קובץ)
- padding[3]  : יישור
```

רשומה ריקה מזוהה לפי `name[0] == '\0'`.

קבצים בתוך תיקייה נשמרים עם שם בפורמט `dirname/filename`.

## טיפול במקרי קצה

- שם קובץ/תיקייה ארוך מ-20 תווים — זורק שגיאה
- `cat` ו-`edit` על תיקייה — זורקים שגיאה
- `touch dir/file` כאשר `dir` לא קיים — זורק שגיאה
- `ls <dir>` כאשר `<dir>` לא קיים — זורק שגיאה
- `ls` מציג `/` בסוף שם תיקיות (למשל `docs/`) להבדיל מקבצים
- `rm` על תיקייה — זורק שגיאה ומפנה ל-`rmdir`
- `touch` על קובץ קיים — זורק שגיאה
- `mkdir` על תיקייה קיימת — זורק שגיאה
- `rmdir` על תיקייה שלא קיימת — זורק שגיאה
- `mv` לשם קיים — זורק שגיאה
- `mv` על מקור שלא קיים — זורק שגיאה

## חלק ב' — תמיכה בתיקיות

מומש! נוספו 3 פקודות:

- **`mkdir <path>`** — יצירת תיקייה חדשה. שגיאה אם כבר קיימת.
- **`rmdir <path>`** — מחיקת תיקייה וכל הקבצים שבתוכה. שגיאה אם לא קיימת.
- **`mv <src> <dest>`** — הזזת/שינוי שם קובץ או תיקייה. אם `dest` היא תיקייה קיימת, הקובץ מועבר לתוכה. אם `src` היא תיקייה, כל הקבצים שבתוכה מתעדכנים גם הם.

# my-fs-starter-code
#מרטת הפרוייקט
לממש מערכת קבצים של מערכת הפעלה עם פונקציות בסיסיות (touch,ls,rm,cat...)
#איך לקמפל ולהריץ 
cmake -S . -B build 
cmake --build build 
 ./build/myfs /tmp/myfile
  myfs$ touch hello
  myfs$ edit hello
  myfs$ ls
# מימוש הקבצים
מימשתי את הקבצים myfs.h ו myfs.cpp ו-vfs.cpp
הכוללות את הפונקציות: format(),create_file,get_content,set_content,list_dir,remove_file
והstruct file-description 
במטרה לאחסן נתונים על כל קובץ:מיקום,גודל ושם
# איך נשמר המידע בזכרון 
## How data is stored

  The data is stored in a binary file (block device) of 1MB.
  The layout is as follows:

  Bytes 0-4:      Header (magic "MYFS" + version byte)
  Bytes 5-3204:   File table - 100 entries x 32 bytes each
  Bytes 3205-1MB: Data area - file contents

  Each entry (32 bytes):
  - name[21]    : file name (null-terminated, max 20 chars)
  - padding[3]  : alignment padding
  - size[4]     : file content size in bytes (uint32_t)
  - location[4] : offset of file content in the data area (uint32_t)

  An empty entry is identified by name[0] == '\0'.
  File i stores its content at offset: 3205 + i * 10453.

#האם מימשתי את חלק ב:
כרגע לא
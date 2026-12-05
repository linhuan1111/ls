# ls
|ls 命令行参数|意思|
|:------:|:------:|
|-a|显示所有文件，包括隐藏文件|
|-l|显示详细信息|
|-R|递归列出子数列|
|-t|按时间顺序排序|
|-r|逆序|
|-i|显示文件的inode编号(文件元信息)|
|-s|显示文件大小|

默认按照文件名排序

文件名存放在目录当中，但Linux系统内部不使用文件名，而是使用inode号码识别文件。对于系统来说文件名只是inode号码便于识别的别称。
#### ls -i:
直接查看文件inode号码，也可以通过stat查看文件inode信息(包括inode号、文件类型、硬连接数、权限、所有权、大小、时间戳...)查看inode号码。

#### 表面上，用户通过文件名打开文件，实际上，系统内部将这个过程分为三步：
1. 系统找到这个文件名对应的inode号码；
2. 通过inode号码，获取inode信息；
3. 根据inode信息，找到文件数据所在的block，并读出数据。
4. 其实系统还要根据inode信息，看用户是否具有访问的权限，有就指向对应的数据block，没有就返回权限拒绝。

## 基础知识：
1.命令行参数：
argc 和 argv 是 C 语言 main 函数用来接收命令行输入的参数
argc：参数的个数。
argv：参数内容组成的字符串数组。

例如：

./my_ls -a /tmp

argc=3

argv[0]=./my_ls
argv[1]=-a
argv[2]=/temp

2.读取目录：
opendir() 打开目录，readdir()每次读取一个目录项，closedir()关闭目录。
readdir() 每次返回一个目录项，但返回顺序不一定按文件名字母排列。
如果想让 ls 按名称排序，就要把读到的文件名先保存起来，读完后再排序，然后输出。
如果不要求排序，也可以读到一个名字就立刻打印；这样更简单，也少占内存。

C 语言标准库本身没有目录读取函数，跨平台或类 Unix（Linux / macOS）系统通常使用 POSIX 的 <dirent.h> 接口：opendir()、readdir() 和 closedir()。

### 核心函数

• opendir(const char *name)：打开目录，成功返回 DIR * 目录流指针，失败返回 NULL。
• readdir(DIR *dirp)：读取下一个目录项，返回 struct dirent *；到达末尾或出错返回 NULL。常见字段：d_name（文件名）、d_type（文件类型，如 DT_REG 普通文件、DT_DIR 目录，部分文件系统可能为 DT_UNKNOWN）。
• closedir(DIR *dirp)：关闭目录流，释放资源。
3.查询属性：
要显示文件类型、权限、大小、修改时间等信息，通常还要调用 stat() 或 lstat()。
stat()：跟随符号链接，查看链接指向的目标。
lstat()：查看符号链接本身。

4.筛选与排序：
程序可以跳过隐藏文件，也可以收集文件名后按字母顺序排序。目录读取接口本身不保证结果按字母排序。

5.输出格式：
最简单的是逐行打印名称。长格式则需要把权限、链接数、所有者、大小、时间和名称排成一行。格式化输出时还要考虑列宽和终端显示。

6.错误处理与资源管理:
目录打不开、属性查询失败时，程序应报告错误并继续或退出。成功打开的目录应关闭；动态分配的内存也应释放。

### 查找文件信息

头文件：<sys/types.h>，<sys/stat.h>，<unistd.h>

stat函数返回与此命名文件有关的信息结构
fstat函数获取已在描述符fields上打开文件的有关信息
lstat函数类似于stat但是当命名的文件是一个符号链接时，lstat返回该符号链接的有关信息，而不是由该符号链接引用文件的信息。

stat：获取链接文件的信息时，具有穿透能力，直接穿越链接文件，获取所被链接文件的信息。
lstat：获取链接文件的信息，无穿透能力

```
int stat(const char *path, struct stat *buf);//不是要const类型，是保证不改内容
int fstat(int filedes, struct stat *buf);
int lstat(const char *path, struct stat *buf);
```
参数buf是指针，它指向一个用于保存文件描述信息的结构，由函数填写结构内容。即下面这个结构体的指针，根据现实情况变化

```
struct stat { 
    dev_t         st_dev;       //文件的设备编号 
    ino_t         st_ino;       //节点 8字节无符号整形
    mode_t        st_mode;      //文件的类型和存取的权限 
    nlink_t       st_nlink;     //连到该文件的硬连接数目，刚建立的文件值为1 8字节整数
    uid_t         st_uid;       //用户ID  4字节整数
    gid_t         st_gid;       //组ID   4字节整数
    dev_t         st_rdev;      //(设备类型)若此文件为设备文件，则为其设备编号 
    off_t         st_size;      //文件字节数(文件大小)  8字节整形
    unsigned long st_blksize;   //块大小(文件系统的I/O 缓冲区大小) 
    unsigned long st_blocks;    //块数 
    time_t        st_atime;     //最后一次访问时间 
    time_t        st_mtime;     //最后一次修改时间 8字节，秒数
    time_t        st_ctime;     //最后一次改变时间(指属性) 
}; 
```
#### 文件类型：
普通文件，目录文件，块特殊文件，字符特殊文件，套接字，FIFO，符号链接.
文件类型信息包含在stat结构的st_mode成员中,可以用如下的宏确定文件类型,这些宏是stat结构中st_mode的成员

S_ISREG();普通文件

S_ISDIR();目录文件

S_ISBLK();块特殊文件

S_ISCHR();字符特殊文件

S_ISSOCK();套接字

S_ISFIFO();FIFO

S_ISLNK();链接

• 所有者（User）权限
	• S_IRUSR：所有者可读（00400）
	• S_IWUSR：所有者可写（00200）
	• S_IXUSR：所有者可执行（00100）
• 所属组（Group）权限
	• S_IRGRP：所属组可读（00040）
	• S_IWGRP：所属组可写（00020）
	• S_IXGRP：所属组可执行（00010）
• 其他人（Others）权限
	• S_IROTH：其他人可读（00004）
	• S_IWOTH：其他人可写（00002）
	• S_IXOTH：其他人可执行（00001）

Unix 系统中用来判断文件类型的宏（在 Python 的 stat 模块中也有同名函数），用于检查 stat 结构体中的 st_mode 是否表示常规文件（regular file）。

特殊：（也会显示）
setuid 权限    S_ISUID

对可执行文件设置 setuid 权限时，将对运行该文件的进程授予基于文件属主的访问权限。该访问权限不是基于正在运行可执行文件的用户。使用此特殊权限，用户可以访问通常只有属主才可访问的文件和目录。
此特殊权限会带来安全风险。一些确定的用户甚至可以在 setuid 进程执行完毕后，找到保持由该进程授予他们的权限的方法。

在程序中使用具有保留 UID (0–100) 的 setuid 权限可能无法正确设置有效的 UID。请使用 shell 脚本或避免将保留的 UID 用于 setuid 权限。

setgid 权限    S_ISGID

setgid 权限与 setuid 权限类似。可将进程的有效组 ID (group ID, GID) 更改为拥有该文件的组，并基于授予该组的权限对用户授权访问权限。/usr/bin/mail 命令拥有 setgid 权限：
将 setgid 权限应用于目录时，该目录中已创建的文件将属于该目录所属于的组。这些文件不属于创建进程所属于的组。在目录中拥有写和执行权限的任何用户都可以在其中创建文件。但是，文件将属于拥有该目录的组，而不是用户所属于的组。

应对系统中未经授权使用 setgid 权限获取超级用户功能的情况进行监视。可疑权限为非常规组而不是 root 或 bin 授予对此类程序的访问权限。要搜索并列出所有使用此权限的文件，请参见如何使用特殊文件权限查找文件。

Sticky 位   S_ISVTX

sticky 位是保护目录中文件的权限位。如果对目录设置了 sticky 位，则只有文件属主、目录属主或特权用户才可以删除文件。root 用户和主管理员角色即是特权用户。sticky 位禁止用户从公共目录（如 /tmp）中删除其他用户的文件：

基本用途
• 返回值：如果 mode 来自常规文件，返回非零值（真）；否则返回 0（假）。
• 常见来源：通常先通过 stat()、lstat() 或 fstat() 获取 struct stat，再传入 sb.st_mode。

#### 返回说明：
成功执行时，返回0。失败返回-1，errno被设为以下的某个值
EBADF： 文件描述词无效
EFAULT： 地址空间不可访问
ELOOP： 遍历路径时遇到太多的符号连接
ENAMETOOLONG：文件路径名太长
ENOENT：路径名的部分组件不存在，或路径名是空字串
ENOMEM：内存不足
ENOTDIR：路径名的部分组件不是目录

### 拼接路径
snprintf：格式化输出字符串，并将结果写入到指定的缓冲区
```
int snprintf ( char * str, size_t size, const char * format, ... );
```
char * str:目标地址；
size_t size：限定长度；
const char * format：格式化
...:来源，依旧指针


### 排序
qsort 是 C 语言标准库（头文件 <stdlib.h>）中的通用数组排序函数，通常采用快速排序（或混合排序）实现，平均时间复杂度为 O(nlog n)，直接原地修改数组且无返回值。

函数原型与参数
```
void qsort(void *base, size_t nmemb, size_t size,int (*compar)(const void *, const void *));
 ```

• base：指向待排序数组首元素的指针。
• nmemb：数组中元素的个数。
• size：每个元素占用的字节数（通常用 sizeof 获取）。
• compar：比较函数指针，接收两个 const void * 参数，返回：
	• 小于 0：第一个参数排在第二个参数之前（升序时即前者小于后者）。
	• 等于 0：两者顺序不变（相等元素在排序后的相对位置未指定/不稳定）。
	• 大于 0：第一个参数排在第二个参数之后。

#### 比较1数字大小（时间排序）(小到大)
```
    int bijiao(const void *a,const void *b)  //大(晚)的在前，降序
    {
        time_t ia=((struct wenjian*)a)->shujv.st_mtime;//根据结构体大小向后读字节，必须先强转
        time_t ib=((struct wenjian*)b)->shujv.st_mtime;
        return (ia>ib)-(ia<ib);
    }
```
#### 比较2字符串（文件名排序）（小到大）
```
int strcmp(const char *str1, const char *str2)
```
strcmp，比较函数，指针进入字符串挨个字符比较，遇'\0'为止

如果 string1 小于 string2 ，则返回小于0 的值；
如果 string1 大于 string2 ，则返回大于0 的值；
如果它们相等，则返回 0 。

### -R 递归
ls -R 会递归列出目标目录及其所有子目录的内容，输出按“目录标题 + 对应内容列表”分块展示，各块之间用空行分隔。

典型输出示例：

假设目录结构为：
• project/ 下有 README.md 和子目录 src/
• src/ 下有 main.py 和空目录 tests/
执行 ls -R project 的输出形式如下：
```
text
project:
README.md  src

project/src:
main.py  tests

project/src/tests:
```
输出结构特点

• 路径头（带冒号 :）：每个被列出的目录开头都会单独一行显示其路径（如 project/src:），方便区分不同层级的文件归属。

• 空行分隔：每完成一个目录的内容输出，通常会空一行再进入下一个子目录。

• 遍历顺序：通常按目录名称的字母顺序逐层深入遍历；遇到空子目录（如 project/src/tests:）时，仅输出路径头，下方无条目。

• 默认不包含隐藏文件：除非同时加上 -a 或 -A（例如 ls -laR），否则以 . 开头的隐藏文件和隐藏目录不会出现在输出中。

### 彩色输出的实现
ls --color=auto 会根据文件类型着色。颜色配置存储在 LS_COLORS 环境变量中：
```
echo $LS_COLORS
// rs=0:di=01;34:ln=01;36:mh=00:pi=40;33:so=01;35:...
```
格式是 类型代码=ANSI颜色码。解析逻辑：
```
char *ls_colors = getenv("LS_COLORS");// 根据 d_type 或文件扩展名匹配颜色码
if (S_ISDIR(mode)) {
    printf("\033[01;34m%s\033[0m", name);  // 蓝色目录
} else if (mode & S_IXUSR) {
    printf("\033[01;32m%s\033[0m", name);  // 绿色可执行
}
```
ls的输出颜色有以下几种，
白色：表示普通文件
蓝色：表示目录
绿色：表示可执行文件
红色：表示压缩文件
浅蓝色：链接文件
红色闪烁：表示链接 的文件有问题
黄色：表示设备文件
灰色：表示其他文件

### 显示用户名/组名
getpwuid函数返回一个指向passwd结构的指针，该结构体包含的内容如下：
```
struct passwd {
               char   *pw_name;       /* username */
               char   *pw_passwd;     /* user password */
               uid_t   pw_uid;        /* user ID */
               gid_t   pw_gid;        /* group ID */
               char   *pw_gecos;      /* user information */
               char   *pw_dir;        /* home directory */
               char   *pw_shell;      /* shell program */
           };
```
函数名	getpwuid
相关函数	getpwnam，getpwnam_r，getpwuid_r
表头文件	#include <sys/types.h>  、#include <pwd.h>
函数定义	struct passwd *getpwuid(uid_t uid);
函数说明	getpwuid（）根据用户ID返回passwd结构体的用户信息。
返回值	返回passwd结构的指针
```
#include <iostream>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <errno.h>
#include <unistd.h>
 
using namespace std;
 
int main()
{
    struct passwd *pwd;
    uid_t loguid = getuid(); //有效的uid
    pwd = getpwuid(loguid);
    printf("uid_t=========================%d\n", loguid);
    printf("logname=======================%s\n", pwd->pw_name);
    printf("passwd========================%s\n", pwd->pw_passwd);
    printf("pw_uid========================%d\n", pwd->pw_uid);
    printf("pw_gid========================%d\n", pwd->pw_gid);
    printf("pw_gecos======================%s\n", pwd->pw_gecos);
    printf("pw_dir========================%s\n", pwd->pw_dir);
    printf("pw_shell======================%s\n", pwd->pw_shell);
 
    cout << "Hello World!" << endl;
    return 0;
}
```
### 显示时间
```
#include time 

struct tm {
    int tm_year;   // 年份，从1900算起
    int tm_mon;    // 月，0~11
    int tm_mday;   // 日，1~31
    int tm_hour;   // 时
    int tm_min;    // 分
    int tm_sec;    // 秒
    ...
};

struct tm *localtime_r(const time_t *timeval, struct tm *result);//前装进后，改格式年月日

size_t strftime(char *str, size_t maxsize, const char *format, const struct tm *timeptr)
```
参数
str -- 这是指向目标数组的指针，用来复制产生的 C 字符串。
maxsize -- 这是被复制到 str 的最大字符数。
format -- 这是 C 字符串，包含了普通字符和特殊格式说明符的任何组合。
用到的strftime格式符说明
%d：补零两位的日期（取值范围01~31）
%m：补零两位的月份（取值范围01~12）
%Y：四位完整年份
%H：24小时制补零两位的小时（取值范围00~23）
%M：补零两位的分钟（取值范围00~59）
%S：补零两位的秒数（取值范围00~59）
### 显示链接
```
#include<unistd.h>
ssize_t readlink(const char *path, char *buf, size_t bufsiz);
```
函数说明：

readlink()会将参数path的符号链接内容存储到参数buf所指的内存空间，返回的内容不是以\000作字符串结尾，但会将字符串的字符数返回，这使得添加\000变得简单。若参数bufsiz小于符号连接的内容长度，过长的内容会被截断，如果 readlink 第一个参数指向一个文件而不是符号链接时，readlink 设 置errno 为 EINVAL 并返回 -1。 readlink()函数组合了open()、read()和close()的所有操作。

返回值：
执行成功则返回字符串的字符数，失败返回-1， 错误代码存于errno。
#define _GNU_SOURCE

#include<stdio.h>//printf,perror打印错误信息
#include<dirent.h>//打开、读取、关闭文件
#include<string.h>//strcpy,strcmp搬运字符串
#include<stdlib.h>//realloc,qsort排序
#include<time.h>//localtime_r,strftime格式化时间
#include<sys/types.h>//很多类型
#include<sys/stat.h>//定义struct stat和其他文件类型的宏
#include<unistd.h>//readlink
#include<limits.h>//防溢出，要用PATH_MAX(文件路径名的最大长度限制)
#include<pwd.h>//getpwuid，根据UID查用户名
#include<grp.h>//getgrgid，根据GID查组名

//初始化什么呢？根据函数定义
    DIR *dir;//系统提前定义好的一个类型，代表"一个被打开的目录"的地址
    struct wenjian
    {
        char name[256];
        struct stat shujv;
    };
    struct dirent *du;//#include<dirent.h>里面定义的，直接用

   int a=0;//'.'开头的
   int l=0;
   int R=0;
   int t=0;
   int r=0;
   int i=0;
   int s=0;

   static size_t strbuf_next_alloc(size_t alloc, size_t need)
{
    if (alloc == 0)
        alloc = 1;
    while (alloc < need)
    {
        if (alloc > ((size_t)-1) / 2) //防溢出
        {
            alloc = need;
            break;
        }
        alloc *= 2;
    }
    return alloc;
}

//根据UID查用户名，查不到就显示数字
void user_name(uid_t uid,char *name,size_t size)
{
    struct passwd *pwd=getpwuid(uid);
    if(pwd!=NULL) snprintf(name,size,"%s",pwd->pw_name);
    else snprintf(name,size,"%u",(unsigned int)uid);
}

//根据GID查组名，查不到就显示数字
void group_name(gid_t gid,char *name,size_t size)
{
    struct group *grp=getgrgid(gid);
    if(grp!=NULL) snprintf(name,size,"%s",grp->gr_name);
    else snprintf(name,size,"%lu",(unsigned long)gid);
}

void qianzhui(mode_t m,char buf[11])
{
   buf[0]=S_ISDIR(m)?'d':S_ISREG(m)?'-':S_ISLNK(m)?'l':S_ISSOCK(m)?'s':S_ISCHR(m)?'c':S_ISBLK(m)?'b':S_ISFIFO(m)?'p':'?';//判断文件类型
    buf[1]=(m&S_IRUSR)?'r':'-';//所有者读
    buf[2]=(m&S_IWUSR)?'w':'-';//所有者写
    buf[3]=(m&S_IXUSR)?'x':'-';//所有者执行
    buf[4]=(m&S_IRGRP)?'r':'-';
    buf[5]=(m&S_IWGRP)?'w':'-';
    buf[6]=(m&S_IXGRP)?'x':'-';
    buf[7]=(m&S_IROTH)?'r':'-';
    buf[8]=(m&S_IWOTH)?'w':'-';
    buf[9]=(m&S_IXOTH)?'x':'-';
    if(m&S_ISUID) buf[3]=(m&S_IXUSR)?'s':'S';//setuid位，将对运行该文件的进程授予基于文件属主的访问权限。该访问权限不是基于正在运行可执行文件的用户
    if(m&S_ISGID) buf[6]=(m&S_IXGRP)?'s':'S';//setgid位，可将进程的有效组 ID (group ID, GID) 更改为拥有该文件的组，并基于授予该组的权限对用户授权访问权限。
    if(m&S_ISVTX) buf[9]=(m&S_IXOTH)?'t':'T';//粘滞位，只有文件属主、目录属主或特权用户才可以删除文件
    buf[10]='\0';
}

int shunxu(const void *a,const void *b)
{
    int z=strcmp(((struct wenjian*)a)->name,((struct wenjian*)b)->name);
    return z;
}

int shijian(const void *a,const void *b)//大(晚)的在前，降序
{
    time_t ia=((struct wenjian*)a)->shujv.st_mtime;
    time_t ib=((struct wenjian*)b)->shujv.st_mtime;
    return (ia<ib)-(ia>ib);
}

//打印
void dayin(struct wenjian *wj,const char *quanlujing,int owner_width,int group_width,int size_width)
{
    char buf[11]={0};
    char owner[64],group[64],time[32];
    struct tm tm_buf;
    mode_t m=wj->shujv.st_mode;
    qianzhui(m,buf);
    user_name(wj->shujv.st_uid,owner,sizeof(owner));
    group_name(wj->shujv.st_gid,group,sizeof(group));
    localtime_r(&wj->shujv.st_mtime,&tm_buf);
    strftime(time,sizeof(time),"%b %e %H:%M",&tm_buf);

    if(i==1) printf("%lu ",(unsigned long)wj->shujv.st_ino);
    if(s==1) printf("%llu ",(unsigned long long)((wj->shujv.st_blocks+1)/2));//块数，不是字节数
    if(l==1)
    {
        printf("%s %2lu %-*s %-*s %*lld %s",buf,(unsigned long)wj->shujv.st_nlink,owner_width,owner,group_width,group,size_width,(long long)wj->shujv.st_size,time);
    }
    if(S_ISDIR(m)) printf(" \033[1;34m%s\033[0m",wj->name);//目录蓝
    else if(S_ISLNK(m)) printf(" \033[1;36m%s\033[0m",wj->name);//链接青
    else if(S_ISREG(m)&&(m&S_IXUSR)) printf(" \033[1;32m%s\033[0m",wj->name);//可执行绿
    else printf(" %s",wj->name);

    if(l==1&&S_ISLNK(m))
    {
        char target[4096];
        ssize_t len=readlink(quanlujing,target,sizeof(target)-1);
        if(len==-1) perror("readlink");
        else { target[len]='\0'; printf("->%s",target); }
    }
    printf("\n");
}

//拼路径：末尾带/就不重复加/
void pinlujing(char *out,size_t size,const char *path,const char *name)
{
    size_t len=strlen(path);
    if(len>0&&path[len-1]=='/') snprintf(out,size,"%s%s",path,name);
    else snprintf(out,size,"%s/%s",path,name);
}

//列一个目录
void mulu(const char *lujing)
{
    struct wenjian *wj=NULL;
    size_t alloc=0;
    int shu=0;//记录在wj存了多少个文件名
    char qlujing[PATH_MAX];

    dir=opendir(lujing);
    if(dir==NULL)
    {
        perror("opendir");
        return;
    }

    while((du=readdir(dir))!=NULL)
    {
        if((a==0)&&(du->d_name[0]=='.'))
        {
            continue;
        }
        alloc=strbuf_next_alloc(alloc,shu+1);
        struct wenjian *newbuf=(struct wenjian *)realloc(wj,alloc*sizeof(struct wenjian));
        if(newbuf==NULL)
        {
            perror("realloc");
            free(wj);
            closedir(dir);
            return;
        }
        wj=newbuf;
        strcpy(wj[shu].name,du->d_name);
        pinlujing(qlujing,sizeof(qlujing),lujing,du->d_name);
        lstat(qlujing,&wj[shu].shujv);
        shu++;
    }
    closedir(dir);

    if(t==1) qsort(wj,shu,sizeof(struct wenjian),shijian);//按时间排序
    else qsort(wj,shu,sizeof(struct wenjian),shunxu);//按名字排序

    //算三列的最大宽度，让不同长度的名字也能对齐
    int owner_width=8,group_width=8,size_width=8;
    for(int j=0;j<shu;j++)
    {
        char owner[64],group[64],time[32],size_str[32];
        user_name(wj[j].shujv.st_uid,owner,sizeof(owner));
        group_name(wj[j].shujv.st_gid,group,sizeof(group));
        strftime(time,sizeof(time),"%b %e %H:%M",&tm_buf);
        snprintf(size_str,sizeof(size_str),"%lld",(long long)wj[j].shujv.st_size);
        int len=strlen(owner);
        if(len>owner_width) owner_width=len;
        len=strlen(group);
        if(len>group_width) group_width=len;
        len=strlen(size_str);
        if(len>size_width) size_width=len;
    }

    if(l==1)//total
    {
        unsigned long long total=0;
        for(int j=0;j<shu;j++) total+=wj[j].shujv.st_blocks;//st_blocks 是文件"占了多少个 512字节的块"。512字节的块数 → 1KB的块数。系统-l的total就是按1KB算的。
        printf("total %llu\n",(total+1)/2);//向上取整
    }

    for(int j=0;j<shu;j++)
    {
        int y=j;
        if(r==1) y=shu-1-j;//逆序
        pinlujing(qlujing,sizeof(qlujing),lujing,wj[y].name);
        dayin(&wj[y],qlujing,owner_width,group_width,size_width);
    }

    if(R==1)
    {
        for(int j=0;j<shu;j++)
        {
            int y=j;
            if(r==1) y=shu-1-j;  //-r时递归顺序也反过来
            if((strcmp(wj[y].name,".")!=0)&&(strcmp(wj[y].name,"..")!=0))
            {
                if(S_ISDIR(wj[y].shujv.st_mode))
                {
                    char qqlujing[PATH_MAX];
                    pinlujing(qqlujing,sizeof(qqlujing),lujing,wj[y].name);
                    printf("\n%s:\n",qqlujing);
                    mulu(qqlujing);
                }
            }
        }
    }
    free(wj);
}

void ls(const char*lujing[],int jing)
{
    if(jing==0) jing=1;

    //先打印非目录参数（文件）
    for(int x=0;x<jing;x++)
    {
        struct stat st;
        if(lstat(lujing[x],&st)==-1)
        {
            perror(lujing[x]);
            continue;
        }
        if(!S_ISDIR(st.st_mode))
        {
            struct wenjian wj;
            snprintf(wj.name,sizeof(wj.name),"%s",lujing[x]);
            wj.shujv=st;
            dayin(&wj,lujing[x],8,8,8);
        }
    }

    //再打印目录参数（带标题）
    int first=1;
    for(int x=0;x<jing;x++)
    {
        struct stat st;
        if((lstat(lujing[x],&st)==-1)||(!S_ISDIR(st.st_mode))) continue;
        if((jing>1)||(R==1))
        {
            if(!first) printf("\n");
            first=0;
            printf("%s:\n",lujing[x]);
        }
        mulu(lujing[x]);
    }
}

int main(int argc,char *argv[])
{
    const char*lujing[PATH_MAX]={0};//"."表示当前路径
    lujing[0]=".";
    int jing=0;

    //读取命令行参数、路径
    for(int z=1;z<argc;z++)
    {
        if(argv[z][0]=='-')//argv本身就是两层，外层会用' '隔开，内层可以再一个个看
        {
            int f=0;
            while(argv[z][f]!='\0')//例：-art 是一整块，整个词是外层的一块，以'\0'结尾
            {
                f++;
                if(argv[z][f]=='a') a=1;
                if(argv[z][f]=='l') l=1;
                if(argv[z][f]=='R') R=1;
                if(argv[z][f]=='t') t=1;
                if(argv[z][f]=='r') r=1;
                if(argv[z][f]=='i') i=1;
                if(argv[z][f]=='s') s=1;
            }
        }
        else
        {
            lujing[jing]=argv[z];
            jing++;
        }
    }
    ls(lujing,jing);
    return 0;
}
#define _GNU_SOURCE

#include<stdio.h>//printf,perror打印错误信息
#include<dirent.h>//打开、读取、关闭文件
#include<string.h>//strcpy（目标，来源），搬运字符串，带'\0'；对比memcpy（目标，来源，字节数）,不带'\0'
#include<stdlib.h>//用strbuf了，realloc之类的//qsort排序
#include<time.h>
#include<sys/types.h>//很多类型
#include<sys/stat.h>//定义struct stat和其他文件类型的宏
#include<unistd.h>
#include<limits.h>//防溢出，要用PATH_MAX(文件路径名的最大长度限制)
//初始化什么呢？根据函数定义
    DIR *dir;//系统提前定义好的一个类型，代表"一个被打开的目录"的地址
    struct wenjian
    {
        char name[256];
        struct stat shujv;
    };
    struct dirent *du;//#include<dirent.h>里面定义的，直接用,不能加新的类
    
    /*
    struct dirent
    {
    __ino_t d_ino; (inode 编号)             
    __off_t d_off; (目录内部的偏移量)             
    unsigned short d_reclen; (这一条记录占多少字节)  
    unsigned char d_type; (类型：普通文件/目录/链接…)     
    char d_name[256]; (文件名字符串)         
    };
    */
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

void qianzhui(mode_t m,char buf[11])
{
   buf[0]=S_ISDIR(m)?'d':S_ISREG(m)?'-':S_ISLNK(m)?'l':S_ISSOCK(m)?'s':'?';//判断文件类型，下为判断权限
    buf[1]=(m&S_IRUSR)?'r':'-';//读//按位与，有0就为0；表达式 m & S_IRUSR（假设 m 就是 st_mode）是标准的按位与（Bitwise AND）位掩码操作，
    buf[2]=(m&S_IWUSR)?'w':'-';//写//用来检测文件所有者是否具有“读”权限。宏定义的值：S_IRUSR 在系统头文件中被定义二进制 0000 0001 0000 0000）。
    buf[3]=(m&S_IXUSR)?'x':'-';//执行//只有代表“所有者读权限”的那一位是 1，其余位全为 0。
    buf[4]=(m&S_IRGRP)?'r':'-';
    buf[5]=(m&S_IWGRP)?'w':'-';
    buf[6]=(m&S_IXGRP)?'x':'-';
    buf[7]=(m&S_IROTH)?'r':'-'; 
    buf[8]=(m&S_IWOTH)?'w':'-';
    buf[9]=(m&S_IXOTH)?'x':'-';
    buf[10]='\0';                      
}

int shunxu(const void *a,const void *b)
{
    int z=strcmp(((struct wenjian*)a)->name,((struct wenjian*)b)->name);
    return z;
}

int shijian(const void *a,const void *b)//大(晚)的在前，降序
{
    time_t ia=((struct wenjian*)a)->shujv.st_mtime;//根据结构体向后读字节，必须先强转
    time_t ib=((struct wenjian*)b)->shujv.st_mtime;
    return (ia<ib)-(ia>ib);
}

void ls(const char*lujing[],int jing)
{
     //路径循环
    if(jing==0) jing=1;
    for(int x=0;x<jing;x++)//jing等于实际存的格子个数(从1开始数)
    {
        struct wenjian *wj=NULL;
        size_t alloc=0;
        int shu=0;//记录在wj存了多少个文件名
        char qlujing[PATH_MAX];
        //读取文件名
        dir=opendir(lujing[x]);
        if(dir==NULL)
        {
            perror("opendir");  //打印错误信息
            continue;
        }

        //存储文件名
        while((du=readdir(dir))!=NULL)//现在本身就是打印全体的，需要在没有-a的时候隐藏隐藏文件
        {
            if((a==0)&&(du->d_name[0]=='.'))
            {
                continue;
            }
            alloc=strbuf_next_alloc(alloc,shu+1);
            struct wenjian *newbuf = (struct wenjian *)realloc(wj,alloc*sizeof(struct wenjian));//realloc(要被重新分配的内存块，分配大小字节数)                                                                        //分配大小字节数：个数（size_t)*sizeof(类型)
            if (newbuf == NULL)
            {
                perror("realloc");  //打印错误信息
                return;
            }
            wj=newbuf;
            strcpy(wj[shu].name,du->d_name);//可以把strbuf的动态扩容拿过来

            //存储文件数据
            snprintf (qlujing,sizeof(qlujing),"%s/%s",lujing[x],du->d_name);
            lstat(qlujing,&wj[shu].shujv);//避免递归遇到链接循环//需要lujing+du->d_name//wj的第shu个盒子里面有一个小盒子的地址
            shu++;
        }
        closedir(dir);

        //文件名排序
        if(t==1) 
        {
            qsort(wj,shu,sizeof(struct wenjian),shijian);//时间从新到旧
        }
        else
        {
            qsort(wj,shu,sizeof(struct wenjian),shunxu);//顺序
        }

        if(R==1) printf("%s:\n",lujing[x]);

        //循环文件打印
        for(int j=0;j<shu;j++)//wj的个数，第几个文件。
        {
            int y=j;//实际打印哪个文件
            if(r==1) y=shu-1-j;//逆序
            if(i==1) printf("%lu ",wj[y].shujv.st_ino);
            if(l==1)
            {
                mode_t m=wj[y].shujv.st_mode;
                char buf[11]={0};
                qianzhui(m,buf);
                printf("%s %ld %8d %8d %8ld %ld ",buf,wj[y].shujv.st_nlink,wj[y].shujv.st_uid,wj[y].shujv.st_gid,wj[y].shujv.st_size,wj[y].shujv.st_mtime);
                if(S_ISDIR(wj[y].shujv.st_mode)) //目录，蓝色
                {
                    printf("\033[1;34m%s\033[0m\n", wj[y].name);
                }
                else if(wj[y].shujv.st_mode & S_IXUSR)//可执行，绿色
                {
                    printf("\033[1;32m%s\033[0m\n", wj[y].name);
                }
                else
                {
                    printf("%s\n", wj[y].name);
                }
            }
            else
            {
                if(s==1) printf("%ld ",wj[y].shujv.st_size);
                if(S_ISDIR(wj[y].shujv.st_mode)) //目录，蓝色
                {
                    printf("\033[1;34m%s\033[0m\n", wj[y].name);
                }
                else if(wj[y].shujv.st_mode & S_IXUSR)//可执行，绿色
                {
                    printf("\033[1;32m%s\033[0m\n", wj[y].name);
                }
                else
                {
                    printf("%s\n", wj[y].name);
                }
            }
        }
        if(R==1)
        {
            for(int y=0;y<shu;y++)
            {
                if((strcmp(wj[y].name,".")!=0)&&(strcmp(wj[y].name,"..")!=0))
                {
                    char qqlujing[PATH_MAX];
                    snprintf(qqlujing,sizeof(qqlujing),"%s/%s",lujing[x],wj[y].name);
                    if(S_ISDIR(wj[y].shujv.st_mode))
                    {
                        printf("\n");
                        const char *newlujing[1]={0};
                        newlujing[0]=qqlujing;
                        ls(newlujing,1);
                    }
                }
            }
        }
        //清空wj，为下一个路径准备
        free(wj);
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
        if(argv[z][0]=='-')//argv本身就是两层，外层会用‘ ’隔开，内层可以再一个个看
        {
            int f=0;
            while(argv[z][f]!='\0')//例：-art 是一整块，整个词是外层的一块，以'\0'结尾(感觉可以看作字符串)
            {                      //每个块之间的‘ ’被shell吞掉(so 其实还不明白shell是什么)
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
/* C程序设计秋季大作业.c

   主逻辑：
   1. 输入行数、列数、代数。
   2. 每个格子按 0.2 的概率放 15，表示初始细菌；其余放 0。
   3. 每一代先扫描每个格子周围 8 个方向，统计活邻居数量，
      并用 location_surround 记下哪些方向有菌。
      方向编号：0 左上，1 上，2 右上，3 右，
                4 右下，5 下，6 左下，7 左。
   4. 根据邻居数处理：
      0、1、7、8 个：死亡；
      2、3 个：自己继续活着，并在周围空位随机生一个 15；
      4、5、6 个：保持不变。
   5. 活着的细菌年龄减 1；年龄大于 0 时，按 0.1 概率意外死亡。
   6. 本轮刚生出的 15 用 newborn 标记，本轮不再处理；
      下一轮才开始减年龄。
   7. 输出这一代，清空邻居信息，进入下一代。
*/

#include<stdio.h>//引入库函数
#include<time.h>  //生成随机数
#include<stdlib.h>//生成随机数
#define N 100     //生成数组

//三组数据
int germ[N][N]={0};//细菌所在的位置
int location_surround[N][N][8]={0};//一个细菌周围的位置情况，以左上方为0，顺时针依次增大
int num_surround[N][N]={0};//用来记录细菌周围细菌的数量情况，并以此来判断繁殖情况
int newborn[N][N]={0};//标记本轮刚生成的15，防止本轮重复处理

//函数
        //检查函数：
        //用于判断细菌周围的情况，通过修改location_surround数组和num_surround数组来实现功能
        /*参数：细菌的位置（即germ[i][j]），行，列，总行数，总列数,num_surround[i][j],
        location_surround[i][j][0]*/
void check_surround(int x[][N],int i,int j,int r,int c,int num_surround[][N],int location_surround[][N][8]){//检查周围
    if(i-1>=0&&j-1>=0&&x[i-1][j-1]>0){      //左上角，方向0
        num_surround[i][j]+=1;//邻居数加1
        location_surround[i][j][0]=1;//记录方向
    }
    if(i-1>=0&&x[i-1][j]>0){      //上方，方向1
        num_surround[i][j]+=1;//邻居数加1
        location_surround[i][j][1]=1;//记录方向
    }
    if(i-1>=0&&j+1<c&&x[i-1][j+1]>0){      //右上角，方向2
        num_surround[i][j]+=1;//邻居数加1
        location_surround[i][j][2]=1;//记录方向
    }
    if(j+1<c&&x[i][j+1]>0){      //右方，方向3
        num_surround[i][j]+=1;//邻居数加1
        location_surround[i][j][3]=1;//记录方向
    }
    if(i+1<r&&j+1<c&&x[i+1][j+1]>0){      //右下角，方向4
        num_surround[i][j]+=1;//邻居数加1
        location_surround[i][j][4]=1;//记录方向
    }
    if(i+1<r&&x[i+1][j]>0){      //下方，方向5
        num_surround[i][j]+=1;//邻居数加1
        location_surround[i][j][5]=1;//记录方向
    }
    if(i+1<r&&j-1>=0&&x[i+1][j-1]>0){      //左下角，方向6
        num_surround[i][j]+=1;//邻居数加1
        location_surround[i][j][6]=1;//记录方向
    }
    if(j-1>=0&&x[i][j-1]>0){      //左方，方向7
        num_surround[i][j]+=1;//邻居数加1
        location_surround[i][j][7]=1;//记录方向
    }
 }//检查结束
        //生成函数：
        //用于处理繁殖情况与死亡情况（结构：繁殖->年龄->意外）
        /*参数：num_surround[i][j]，细菌的位置germ[i][j]，
        location_surround[i][j][0]，行，列*/
void birth_surround(int num_surround[][N],int germ[][N],int location_surround[][N][8],int row,int col,int r,int c,int newborn[][N]){//出生/死亡
    short j=0;//用于循环
    int i=0;//随机数,用于繁殖位置的随机

    if(newborn[row][col]==1){//本轮刚生成，不处理
        return;//不减年龄，也不繁殖不死亡
    }

    if(germ[row][col]<=0){//空格不参与繁殖
        return;//直接返回
    }

    if(num_surround[row][col]<8){//邻居不到8个才随机，防止%0
        i=rand()%(8-num_surround[row][col]);//随机数
    }

    switch (num_surround[row][col]){          //考虑繁殖方式，不考虑自然死亡和意外
    case 2:                         //繁衍
    case 3:                         //繁衍
        while(i>=0&&j<8){//找位置，j不能超过7
            if(location_surround[row][col][j]==1){//这个方向有细菌
                j++;//看下一个方向
                continue;//跳过
            }
            else if(i==0){//找到第i个空位，设为15，相当于‘+’
                    if(j==0&&row-1>=0&&col-1>=0){  germ[row-1][col-1]=15; newborn[row-1][col-1]=1; }    //左上角，方向0
                    if(j==1&&row-1>=0){  germ[row-1][col]=15; newborn[row-1][col]=1; }      //上方，方向1
                    if(j==2&&row-1>=0&&col+1<c){  germ[row-1][col+1]=15; newborn[row-1][col+1]=1; }    //右上角，方向2
                    if(j==3&&col+1<c){  germ[row][col+1]=15; newborn[row][col+1]=1; }      //右方，方向3
                    if(j==4&&row+1<r&&col+1<c){  germ[row+1][col+1]=15; newborn[row+1][col+1]=1; }    //右下角，方向4
                    if(j==5&&row+1<r){  germ[row+1][col]=15; newborn[row+1][col]=1; }      //下方，方向5
                    if(j==6&&row+1<r&&col-1>=0){  germ[row+1][col-1]=15; newborn[row+1][col-1]=1; }    //左下角，方向6
                    if(j==7&&col-1>=0){  germ[row][col-1]=15; newborn[row][col-1]=1; }      //左方，方向7
                    break;                       //退出
            }
          else{
            i--;j++;//还不是第i个空位，继续下一个方向
             }
            }
        break;          //退出case
    case 0:             //死亡
    case 1:             //死亡
    case 7:             //死亡
    case 8:             //死亡
        germ[row][col]=0;        //变为空白即是死亡
        break;//退出
    default:            //不变
        break;//退出
    }

    if(germ[row][col]>0) (germ[row][col])--;//自然年龄
    if(germ[row][col]<15&&germ[row][col]>0) {    //意外死亡
        if(0==rand()%10) germ[row][col]=0;//意外死亡概率0.1
    }
}//出生结束
        //显示函数：
        //用于显示和统计
        /*参数：germ[N][N]，行数，列数,代次*/
void printf_germ(int germ[][N],int r,int c,int times){//显示
    int i,j;//用于循环
    int sum=0;//用于统计
    time_t now=time(NULL);//当前时间
    struct tm *t=localtime(&now);//转成本地时间

    for(i=0;i<r;i++){//先统计数量
        for(j=0;j<c;j++){//列
            if(0<germ[i][j]&&germ[i][j]<=15){//活的
                sum+=1;//数量加1
            }
        }
    }

    printf("代次：%06d, 计数：%d\n\n",times,sum);//代次和数量
    printf("时间：%04d-%02d-%02d %02d:%02d:%02d\n\n",t->tm_year+1900,t->tm_mon+1,t->tm_mday,t->tm_hour,t->tm_min,t->tm_sec);//打印时间

    if(times!=0){                   //非初始化
        for(i=0;i<r;i++){           //行
            for(j=0;j<c;j++){       //列
                if(0<germ[i][j]&&germ[i][j]<=15){//活的，15是刚生成的新生菌
                    printf("   *   ");//活的
            }
                else if(germ[i][j]==0) //没的
                     printf("   .   "); //没的
        }
        printf("\n");                   //换行
      }
    }
    else{                           //初始化
        for(i=0;i<r;i++){           //行
            for(j=0;j<c;j++){       //列
                if(0<germ[i][j]&&germ[i][j]<16){//活的
                    printf("   *   ");//活的
            }
                else if(germ[i][j]==0) //没的
                     printf("   .   "); //没的
        }
        printf("\n");                   //换行
     }
    }
    printf("\n\n\n");                   //换行
}//显示结束
        //清空函数
        //用于清空信息数值
        /*参数：num_surround，location_surround*/
void empty(int num_surround[][N],int location_surround[][N][8]){//清空
    int i,j;//循环
    for(i=0;i<N;i++){//行
        for(j=0;j<N;j++){//列
            num_surround[i][j]=0;//邻居数清零
        }
    }
    for(i=0;i<N;i++){//行
        for(j=0;j<N;j++){//列
            for(int k=0;k<8;k++){//8个方向
            location_surround[i][j][k]=0;//方向清零
        }
        }
    }

}//清空结束



int main(){//主函数
    //行数，列数，次数
    int row,colunm,num;//行、列、代数
    //输入部分
    printf("请输入行数，列数，次数（用空格隔开）：");
    scanf("%d%d%d",&row,&colunm,&num);//读入
    //初始化
    srand(time(NULL));//随机种子
    for(int i=0;i<row;i++){//行
        for(int j=0;j<colunm;j++){//列
            if(rand()%5==0){//两成概率
                germ[i][j]=15;//放15
            }
            else
                germ[i][j]=0;//否则空
        }

    }
    printf_germ(germ,row,colunm,0);//显示第0代


    for(int times=1;times<=num;times++){//每代
       for(int i=0;i<row;i++){//行  
        for(int j=0;j<colunm;j++){//列
            newborn[i][j]=0;//清新生标记
        }
       }
       for(int i=0;i<row;i++){//行
        for(int j=0;j<colunm;j++){//列
            check_surround(germ,i,j,row,colunm,num_surround,location_surround);//检查周围
        }
     }
     for(int i=0;i<row;i++){//行
        for(int j=0;j<colunm;j++){//列
            birth_surround(num_surround,germ,location_surround,i,j,row,colunm,newborn);//出生/死亡，新生菌在函数里跳过
        }
     }
      printf_germ(germ,row,colunm,times);//显示
      empty(num_surround,location_surround);//清空
    }
    return 0;//结束
}//主函数结束

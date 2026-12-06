/* bacteria_simulation.c

   Main logic:
   1. Read the number of rows, the number of columns and the number of generations.
   2. Put a 15 in each cell with probability 0.2 as an initial bacterium, 0 otherwise.
   3. Every generation, first scan the 8 directions around each cell, count the live
      neighbours and record which directions are occupied in location_surround.
      Direction index: 0 top-left, 1 top, 2 top-right, 3 right,
                       4 bottom-right, 5 bottom, 6 bottom-left, 7 left.
   4. Then act on the neighbour count:
      0, 1, 7, 8 : dies;
      2, 3       : stays alive and gives birth to one 15 at a random empty neighbour;
      4, 5, 6    : unchanged.
   5. Every surviving bacterium ages by one generation; while its age is still above 0
      it dies by accident with probability 0.1.
   6. A 15 born this generation is marked in newborn and skipped for the rest of this
      generation; it only starts ageing in the next one.
   7. Print this generation, clear the neighbour information, move on to the next.
*/

#include<stdio.h>//library for input and output
#include<time.h>  //for the random seed
#include<stdlib.h>//for rand() and srand()
#define N 100     //size of the boards

//the boards
int germ[N][N]={0};//where the bacteria are
int location_surround[N][N][8]={0};//which directions around a cell are occupied; 0 = top-left, clockwise, up to 7
int num_surround[N][N]={0};//number of live neighbours of a cell, used to decide its fate
int newborn[N][N]={0};//marks the 15s born this generation so they are not processed twice

//functions
        //check function:
        //works out what surrounds a bacterium by updating the
        //location_surround and num_surround arrays
        /*parameters: the cell (germ[i][j]), row, column, total rows, total columns,
        num_surround[i][j], location_surround[i][j][0]*/
void check_surround(int x[][N],int i,int j,int r,int c,int num_surround[][N],int location_surround[][N][8]){//check the surroundings
    if(i-1>=0&&j-1>=0&&x[i-1][j-1]>0){      //top-left, direction 0
        num_surround[i][j]+=1;//one more live neighbour
        location_surround[i][j][0]=1;//remember the direction
    }
    if(i-1>=0&&x[i-1][j]>0){      //top, direction 1
        num_surround[i][j]+=1;//one more live neighbour
        location_surround[i][j][1]=1;//remember the direction
    }
    if(i-1>=0&&j+1<c&&x[i-1][j+1]>0){      //top-right, direction 2
        num_surround[i][j]+=1;//one more live neighbour
        location_surround[i][j][2]=1;//remember the direction
    }
    if(j+1<c&&x[i][j+1]>0){      //right, direction 3
        num_surround[i][j]+=1;//one more live neighbour
        location_surround[i][j][3]=1;//remember the direction
    }
    if(i+1<r&&j+1<c&&x[i+1][j+1]>0){      //bottom-right, direction 4
        num_surround[i][j]+=1;//one more live neighbour
        location_surround[i][j][4]=1;//remember the direction
    }
    if(i+1<r&&x[i+1][j]>0){      //bottom, direction 5
        num_surround[i][j]+=1;//one more live neighbour
        location_surround[i][j][5]=1;//remember the direction
    }
    if(i+1<r&&j-1>=0&&x[i+1][j-1]>0){      //bottom-left, direction 6
        num_surround[i][j]+=1;//one more live neighbour
        location_surround[i][j][6]=1;//remember the direction
    }
    if(j-1>=0&&x[i][j-1]>0){      //left, direction 7
        num_surround[i][j]+=1;//one more live neighbour
        location_surround[i][j][7]=1;//remember the direction
    }
 }//check finished
        //birth function:
        //handles reproduction and death (order: reproduce -> age -> accident)
        /*parameters: num_surround[i][j], the cell germ[i][j],
        location_surround[i][j][0], row, column*/
void birth_surround(int num_surround[][N],int germ[][N],int location_surround[][N][8],int row,int col,int r,int c,int newborn[][N]){//birth and death
    short j=0;//loop index
    int i=0;//random index used to pick a birth place

    if(newborn[row][col]==1){//born this generation, leave it alone
        return;//no ageing, no reproduction, no death
    }

    if(germ[row][col]<=0){//an empty cell does not reproduce
        return;//return immediately
    }

    if(num_surround[row][col]<8){//only draw a random index below 8 neighbours, which avoids % 0
        i=rand()%(8-num_surround[row][col]);//random index
    }

    switch (num_surround[row][col]){          //decide by the neighbour count; natural and accidental death come after
    case 2:                         //reproduce
    case 3:                         //reproduce
        while(i>=0&&j<8){//look for a place; j must stay below 8
            if(location_surround[row][col][j]==1){//this direction is occupied
                j++;//look at the next direction
                continue;//skip this one
            }
            else if(i==0){//the i-th empty direction is found: put a 15 there, the slides' '+'
                    if(j==0&&row-1>=0&&col-1>=0){  germ[row-1][col-1]=15; newborn[row-1][col-1]=1; }    //top-left, direction 0
                    if(j==1&&row-1>=0){  germ[row-1][col]=15; newborn[row-1][col]=1; }      //top, direction 1
                    if(j==2&&row-1>=0&&col+1<c){  germ[row-1][col+1]=15; newborn[row-1][col+1]=1; }    //top-right, direction 2
                    if(j==3&&col+1<c){  germ[row][col+1]=15; newborn[row][col+1]=1; }      //right, direction 3
                    if(j==4&&row+1<r&&col+1<c){  germ[row+1][col+1]=15; newborn[row+1][col+1]=1; }    //bottom-right, direction 4
                    if(j==5&&row+1<r){  germ[row+1][col]=15; newborn[row+1][col]=1; }      //bottom, direction 5
                    if(j==6&&row+1<r&&col-1>=0){  germ[row+1][col-1]=15; newborn[row+1][col-1]=1; }    //bottom-left, direction 6
                    if(j==7&&col-1>=0){  germ[row][col-1]=15; newborn[row][col-1]=1; }      //left, direction 7
                    break;                       //stop
            }
          else{
            i--;j++;//not the i-th empty place yet, move on to the next direction
             }
            }
        break;          //leave the case
    case 0:             //dies
    case 1:             //dies
    case 7:             //dies
    case 8:             //dies
        germ[row][col]=0;        //becomes blank, that is, dead
        break;//leave the case
    default:            //unchanged
        break;//leave the case
    }

    if(germ[row][col]>0) (germ[row][col])--;//age by one generation
    if(germ[row][col]<15&&germ[row][col]>0) {    //accidental death
        if(0==rand()%10) germ[row][col]=0;//0.1 chance of accidental death
    }
}//birth finished
        //display function:
        //prints one generation and counts the bacteria
        /*parameters: germ[N][N], rows, columns, generation number*/
void printf_germ(int germ[][N],int r,int c,int times){//display
    int i,j;//loop counters
    int sum=0;//live bacteria counter
    time_t now=time(NULL);//current time
    struct tm *t=localtime(&now);//convert it to local time

    for(i=0;i<r;i++){//count the live bacteria first
        for(j=0;j<c;j++){//column
            if(0<germ[i][j]&&germ[i][j]<=15){//alive
                sum+=1;//one more
            }
        }
    }

    printf("Generation: %06d, Count: %d\n\n",times,sum);//generation number and count
    printf("Time: %04d-%02d-%02d %02d:%02d:%02d\n\n",t->tm_year+1900,t->tm_mon+1,t->tm_mday,t->tm_hour,t->tm_min,t->tm_sec);//print the time of this generation

    if(times!=0){                   //not the initial board
        for(i=0;i<r;i++){           //row
            for(j=0;j<c;j++){       //column
                if(0<germ[i][j]&&germ[i][j]<=15){//alive; 15 is a brand-new bacterium
                    printf("   *   ");//alive
            }
                else if(germ[i][j]==0) //empty
                     printf("   .   "); //empty
        }
        printf("\n");                   //new line
      }
    }
    else{                           //initial board
        for(i=0;i<r;i++){           //row
            for(j=0;j<c;j++){       //column
                if(0<germ[i][j]&&germ[i][j]<16){//alive
                    printf("   *   ");//alive
            }
                else if(germ[i][j]==0) //empty
                     printf("   .   "); //empty
        }
        printf("\n");                   //new line
     }
    }
    printf("\n\n\n");                   //blank lines between generations
}//display finished
        //clear function:
        //resets the information arrays
        /*parameters: num_surround, location_surround*/
void empty(int num_surround[][N],int location_surround[][N][8]){//clear
    int i,j;//loop counters
    for(i=0;i<N;i++){//row
        for(j=0;j<N;j++){//column
            num_surround[i][j]=0;//reset the neighbour count
        }
    }
    for(i=0;i<N;i++){//row
        for(j=0;j<N;j++){//column
            for(int k=0;k<8;k++){//the 8 directions
            location_surround[i][j][k]=0;//reset the direction
        }
        }
    }

}//clear finished



int main(){//main function
    //rows, columns, generations
    int row,colunm,num;//rows, columns, number of generations
    //input
    printf("Enter rows, columns and generations (separated by spaces): ");//prompt the user
    scanf("%d%d%d",&row,&colunm,&num);//read the three numbers
    //initialisation
    srand(time(NULL));//random seed
    for(int i=0;i<row;i++){//row
        for(int j=0;j<colunm;j++){//column
            if(rand()%5==0){//probability 0.2
                germ[i][j]=15;//place a 15
            }
            else
                germ[i][j]=0;//otherwise empty
        }

    }
    printf_germ(germ,row,colunm,0);//print generation 0


    for(int times=1;times<=num;times++){//one generation
       for(int i=0;i<row;i++){//row
        for(int j=0;j<colunm;j++){//column
            newborn[i][j]=0;//clear the newborn marks
        }
       }
       for(int i=0;i<row;i++){//row
        for(int j=0;j<colunm;j++){//column
            check_surround(germ,i,j,row,colunm,num_surround,location_surround);//check the surroundings
        }
     }
     for(int i=0;i<row;i++){//row
        for(int j=0;j<colunm;j++){//column
            birth_surround(num_surround,germ,location_surround,i,j,row,colunm,newborn);//birth and death; newborns are skipped inside the function
        }
     }
      printf_germ(germ,row,colunm,times);//print
      empty(num_surround,location_surround);//clear
    }
    return 0;//done
}//main finished

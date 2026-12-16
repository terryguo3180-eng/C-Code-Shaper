                                                                                                #include/*cre*/\
                                                                                                <stdio.h>/*en(*/
                                                                                            #include<stdlib.h>/*);prin*/
                                                                                            #include<time.h>/*tf("\33[*/
                                                                                        #ifdef _WIN32/*%dA\33[%dD",ROWS+3,CO*/
                                                                                    #include<conio.h>/*LS+2);}return0;}#include<stdi*/
                                                                                    #include<windows.h>/*o.h>#include<stdlib.h>#incl*/
                                                                                  int getch_timeout(int timeout_ms){clock_t start_time=//
                                                                                  clock();while(clock()-start_time<timeout_ms){if(_kbhit()
                                                                              )return _getch();Sleep(1);}return-1;}/*ude<time.h>#ifdef_WIN*/
                                                                              #else/*32#include<conio.h>#include<windows.h>intgetch_timeou*/
                                                                          #include<signal.h>/*t(inttimeout_ms){clock_tstart_time=clock();w*/
                                                                      #include<sys/select.h>/*hile(clock()-start_time<timeout_ms){if(_kbhi*/
                                                                      #include<termios.h>/*t())return_getch();Sleep(1);}return-1;}#else#in*/
                                                                    #include<unistd.h>/*clude<signal.h>#include<sys/select.h>#include<term*/
                                                                    static struct termios saved_termios;static volatile sig_atomic_t/*ios.*/
                                                                terminal_is_raw=0;static void restore_terminal(void){if(terminal_is_raw){//
                                                                tcsetattr(STDIN_FILENO,TCSANOW,&saved_termios);terminal_is_raw=0;}}static//
        void/*h>#inc*/                                      handle_signal(int signum){restore_terminal();_exit(128+signum);}int/*lude<unis*/
    getch_timeout(int/*t*/                              timeout_ms){struct termios old,new;fd_set read_fds;struct timeval tv;if(tcgetattr(//
    STDIN_FILENO,&old)!=0)                              return-1;new=old;new.c_lflag&=~(ICANON|ECHO);new.c_cc[VMIN]=0;new.c_cc[VTIME]=0;/**/
saved_termios=old;/*d.h>static*/                  terminal_is_raw=1;if(tcsetattr(STDIN_FILENO,/**/        TCSANOW,&new)!=0){terminal_is_raw=
0;return-1;}FD_ZERO(&read_fds);                   FD_SET(STDIN_FILENO,&read_fds);tv.tv_sec=/*str*/        timeout_ms/1000;tv.tv_usec=(/*uc*/
timeout_ms%1000)*1000;int result=-1;          int ret=select(STDIN_FILENO+1,&read_fds,NULL,NULL,          &tv);if(ret>0){unsigned char ch;if
(read(STDIN_FILENO,&ch,1)==1)result=          ch;}restore_terminal();return result;}/*ttermios*/          /*saved_termios;staticvolatilesi*/
#endif/*g_atomic_tterminal_is_raw=0;st*/  /*aticvoidrestore_terminal(void){if(terminal*/                  /*_is_raw){tcsetattr(STDIN_FILEN*/
    #define ROWS 24/*O,TCSANOW,&saved_termios);terminal_is_raw=0;}}staticvoidhandl*/                      /*e_signal(intsignum){restore_te*/
    #define COLS 32/*rminal();_exit(128+signum);}intgetch_timeout(inttimeout_ms){s*/                      /*tructtermiosold,new;fd_setread*/
        enum PixelType{NONE,BODY,FOOD};int screen[ROWS][COLS];int score=0;struct                          Pos{int x;int y;};struct Pos/*_f*/
        head_pos;struct Pos food_pos;int pos_equal(struct Pos pos1,struct Pos pos2                        ){return pos1 .x==pos2 .x&&pos1 .y
            ==pos2 .y;}struct BodyElement{struct Pos pos;struct/*ds;stru*/                                BodyElement*next;};struct/*cttim*/
            BodyElement*snake_tail;struct BodyElement*snake_head;void/*e*/                                body_append(struct Pos pos){struct
                  BodyElement*node=malloc(sizeof(*node));if(!node)exit                                    (1);node->pos=pos;node->next=NULL;
                      if(snake_head){snake_head->next=node;/*valtv*/                                      snake_head=node;}else{snake_head=
                      snake_tail=node;}}void body_remove_tail(void){                                      if(!snake_tail)return;struct/*;i*/
                      BodyElement*node=snake_tail;snake_tail=/*f(t*/                                      snake_tail->next;if(!snake_tail)//
                      snake_head=NULL;free(node);}void print_screen(                                      void){printf("score: %d\n",score);
                  putchar('+');for(int i=0;i<COLS*2;i++)putchar('-');                                     puts("+");for(int i=0;i<ROWS;i++){
                  putchar('|');for(int j=0;j<COLS;j++){switch(screen[i                                    ][j]){case NONE:fputs("  ",stdout)
              ;break;case BODY:fputs("##",stdout);break;case FOOD:fputs("@@",                             stdout);break;}}puts("|");}putchar
            ('+');for(int i=0;i<COLS*2;i++)putchar('-');puts("+");}void/*cgetatt*/                        clear_screen(void){for(int i=0;i<
            ROWS;i++)for(int j=0;j<COLS;j++)screen[i][j]=NONE;}void game_over(void                        ){printf("\33[2J");printf("game o"
        "ver. score: %d\n",score);exit(0);}void game_won(void){printf("\33[2J");/**/                      printf("you win! score: %d\n",/**/
        score);exit(0);}void random_food(void){struct Pos empty_cells[ROWS*COLS];int                      empty_count=0;for(int y=0;y<ROWS;y
    ++){for(int x=0;x<COLS;x++){struct    Pos cell={x,y};int occupied=0;for(struct/*r(STDI*/              BodyElement*part=snake_tail;part;
    part=part->next){if(pos_equal(part->  pos,cell)){occupied=1;break;}}if(!occupied)/*N_F*/              empty_cells[empty_count++]=cell;}}
    if(empty_count==0){game_won(              );return;}food_pos=empty_cells[rand()%empty_count]          ;screen[food_pos.y][food_pos.x]=//
    FOOD;}int main(void){                         srand((unsigned)time(NULL));/*ILENO,&old)!=0)r*/        /*eturn-1;new=old;new.c_lflag&=~*/
    #ifndef _WIN32/*(ICANO*/                      /*N|ECHO);new.c_cc[VMIN]=0;new.c_cc[VTIME]=0;s*/        /*aved_termios=old;terminal_is_r*/
    atexit(/*aw=1;if(tcs*/                              restore_terminal);signal(SIGINT,handle_signal)    ;signal(SIGTERM,handle_signal);//
    #endif/*etattr(STDIN*/                              /*_FILENO,TCSANOW,&new)!=0){terminal_is_raw=*/    /*0;return-1;}FD_ZERO(&read_fds)*/
            /*;F*/                                          clear_screen();int ch="wasd"[rand()%4];head_pos.x=rand()%COLS;head_pos.y=rand()%
            ROWS;                                           body_append(head_pos);random_food();int pause=0;for(;;){int c=getch_timeout(100)
                                                                ;if(c=='\33')game_over();if(c=='p')pause=!pause;if(pause)continue;if(c=='w'
                                                                    ||c=='s'||c=='a'||c=='d')ch=c;screen[head_pos.y][head_pos.x]=NONE;switch
                                                                    (ch){case'w':head_pos.y--;break;case's':head_pos.y++;break;case'a':/*D*/
                                                                      head_pos.x--;break;case'd':head_pos.x++;break;default:break;}if(/*_S*/
                                                                      head_pos.x<0||head_pos.y<0||head_pos.x>=COLS||head_pos.y>=ROWS)/*ET(*/
                                                                          game_over();int ate_food=pos_equal(head_pos,food_pos);if(!ate_food
                                                                          &&snake_tail){struct Pos tail_pos=snake_tail->pos;screen[tail_pos.
                                                                              y][tail_pos.x]=NONE;body_remove_tail();}for(struct BodyElement
                                                                                  *part=snake_tail;part;part=part->next){struct Pos pos=//
                                                                                  part->pos;screen[pos.y][pos.x]=BODY;if(pos_equal(pos,//
                                                                                        head_pos))game_over();}screen[head_pos.y][/**/
                                                                                        head_pos.x]=BODY;body_append(head_pos);if(/**/
                                                                                            ate_food){score++;random_food();}
                                                                                            print_screen();printf("\33[%dA\33"
                                                                                                "[%dD",ROWS+3,COLS+2);}
                                                                                                  return 0;}//
                                                                                                  /*STDIN_FI*/
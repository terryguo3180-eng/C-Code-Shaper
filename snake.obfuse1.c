                                                                                      #include                                /*)*/\
                                                                          <stdio.h>/*;if(!at*/                                /*e_*/
                                                                          #include<stdlib.h>                                  /*fo*/
                                    #include<time.h>/*od&&snake_tail){structPostail_pos=sn*/                              /*ake_tail*/
                            #ifdef _WIN32/*->pos;screen[tail_pos.y][tail_pos.x]=NONE;body_*/                              /*remove_tail();*/                                        /**/
                            #include<conio.h>/*}for(structBodyElement*part=snake_tail;part*/                              /*;part=part->ne*/                                        /**/
                      #include<windows.h>/*xt){structPospos=part->pos;screen[pos.y][pos.x]*/                              /*=BODY;if(pos_equal*/                                  /*(p*/
                  int getch_timeout(int timeout_ms){clock_t start_time=clock();while(clock()                              -start_time<timeout_ms){                  if(_kbhit())return//
                  _getch();Sleep(1);}return-1;}/*os,head_pos))game_over();}screen[head_pos*/                              /*.y][head_pos.x]=BODY*/                  /*;body_append(hea*/
              #else/*d_pos);if(ate_food){score++;random_food();}print_screen();printf("\33[%dA\3*/                            /*3[%dD",ROWS+3,COLS+2*/      /*);}return0;}#include<std*/
            #include<signal.h>/*io.h>#include<stdlib.h>#include<time.h>#ifdef_WIN32#include<conio.*/                          /*h>#include<windows.h>intgetch_timeout(inttimeout_ms){c*/
            #include<sys/select.h>/*lock_tstart_time=clock();while(clock()-start_time<timeout_ms){*/                          /*if(_kbhit())return_getch();Sleep(1);}return-1;}#else#i*/
        #include<termios.h>/*nclude<signal.h>#include<sys/select.h>#include<termios.h>#include<unistd.*/                      /*h>staticstructtermiossaved_termios;staticvolatiles*/
        #include<unistd.h>/*ig_atomic_tterminal_is_raw=0;staticvoidrestore_terminal(void){if(terminal_is*/                      /*_raw){tcsetattr(STDIN_FILENO,TCSANOW,&saved_term*/
        static struct termios saved_termios;static volatile sig_atomic_t terminal_is_raw=0;static void/**/                      restore_terminal(void){if(terminal_is_raw){tcsetattr
      (STDIN_FILENO,TCSANOW,&saved_termios);terminal_is_raw=0;}}static void handle_signal(int signum){/*ios)*/                  restore_terminal();_exit(128+signum);}int/*;term*/
      getch_timeout(int timeout_ms){struct termios old,new;fd_set read_fds;struct timeval tv;if(tcgetattr(/**/                  STDIN_FILENO,&old)!=0)return-1;new=old;new.c_lflag
  &=~(ICANON|ECHO);new.c_cc[VMIN]=0;new.c_cc[VTIME]=0;saved_termios=old;terminal_is_raw=1;if(tcsetattr(/*inal_*/                    STDIN_FILENO,TCSANOW,&new)!=0){/*is_raw=*/
  terminal_is_raw=0;return-1;}FD_ZERO(&read_fds);FD_SET(STDIN_FILENO,&read_fds);tv.tv_sec=timeout_ms/1000;tv.tv_usec                  =(timeout_ms%1000)*1000;int result=-
  1;int ret=select(STDIN_FILENO+1,&read_fds,NULL,NULL,&tv);if(ret>0){unsigned char ch;if(read(STDIN_FILENO,&ch,1)==1                  )result=ch;}restore_terminal();/*0*/
  return result;}/*;}}staticvoidhandle_signal(intsignum){restore_terminal();_exit(128+signum);}intgetch_timeout(intt*/                    /*imeout_ms){structtermi*/
#endif/*osold,new;fd_setread_fds;structtimevaltv;if(tcgetattr(STDIN_FILENO,&old)!=0)return-1;new=old;new.c_lflag&=~(ICAN*/                /*ON|ECHO);new.c*/
#define ROWS 24/*_cc[VMIN]=0;new.c_cc[VTIME]=0;saved_termios=old;terminal_is_raw=1;if(tcsetattr(STDIN_FILENO,TCSANOW,&ne*/                /*w)!=0){termina*/
#define COLS                  32/*l_is_raw=0;return-1;}FD_ZERO(&read_fds);FD_SET(STDIN_FILENO,&read_fds);tv.tv_sec=timeout_ms/*/          /*1000;tv.tv*/
enum/**/                                PixelType{NONE,BODY,FOOD};int screen[ROWS][COLS];int score=0;struct Pos{int x;int y;};struct Pos head_pos;struct
Pos/*_*/                                food_pos;int pos_equal(struct Pos pos1,struct Pos pos2){return pos1 .x==pos2 .x&&pos1 .y==pos2 .y;}struct/*use*/
/*c=(t*/                                        BodyElement{struct Pos pos;struct BodyElement*            next;};struct BodyElement*snake_tail;struct//
/*imeo*/                                              BodyElement*snake_head;void body_append(                  struct Pos pos){struct BodyElement*node=
malloc(                                               sizeof(*node));if(!node)exit(1);node->                    pos=pos;node->next=NULL;if(snake_head){
/*ut_m*/                                                  snake_head->next=node;snake_head=node;}else{              snake_head=snake_tail=node;}}void//
/*s%1000)**/                                                    body_remove_tail(void){if(!         /**/            snake_tail)return;struct BodyElement
*node=/*10*/                                                    snake_tail;snake_tail=/*00;i*/      /**/            snake_tail->next;if(!snake_tail)/**/
snake_head=                                                       NULL;free(node);}void/*ntresul*/  /**/              print_screen(void){printf("scor"
"e: %d\n",                                                            score);putchar('+');for(int i=0;i<                  COLS*2;i++)putchar('-');puts
("+");for(                                                            int i=0;i<ROWS;i++){putchar('|');                   for(int j=0;j<COLS;j++){/**/
switch(/*t*/                                                              screen[i][j]){case NONE:fputs(                  "  ",stdout);break;case BODY
:fputs("##",                                                                stdout);break;case FOOD:fputs(                "@@",stdout);break;}}//
puts("|");}                                                                 putchar('+');for(int i=0;i<                   COLS*2;i++)putchar('-');
puts("+");}                                                                 void clear_screen(void){for(int i=0;i<ROWS;i++)for(int j=0;j<COLS;j++)
  screen[i][j]=                                                                 NONE;}void game_over(void){printf("\33[2J");printf("game over. "
  "score: %d\n",                                                                score);exit(0);}void game_won(void){printf("\33[2J");printf("yo"
  "u win! score: "                                                                "%d\n",score);exit(0);}void random_food(void){struct Pos/*=-*/
  empty_cells[ROWS                                                                *COLS];int empty_count=0;for(int y=0;y<ROWS;y++){for(int x=0;x
  <COLS;x++){struct                                                                   Pos cell={x,y};int occupied=0;for(struct BodyElement*
      part=snake_tail;                                                                part;part=part->next){if(pos_equal(part->pos,cell)){//
      occupied=1;break                                                                ;}}if(!occupied)empty_cells[empty_count++]=cell;}}if(
      empty_count==0){                                                                  game_won();return;}food_pos=empty_cells[rand()%//
        empty_count];screen[                                                                food_pos.y][food_pos.x]=FOOD;}int main(//
        void){srand((/*1;i*/                                                                unsigned)time(NULL));/*ntret=select(STDI*/
        #ifndef _WIN32/*N_FI*/                            /*LENO*/                          /*+1,&read_fds,NULL,NULL,&tv);if(ret>0){*/
            atexit(/*unsignedcha*/                          /*rch;if*/                        restore_terminal);signal(SIGINT,/*(r*/
            handle_signal);signal(                          SIGTERM,                          handle_signal);/*ead(STDIN_FILENO,&c*/
              #endif/*h,1)==1)resu*/                        /*lt=ch;}resto*/                      /*re_terminal();returnresult*/
              clear_screen();int ch="wa"                    "sd"[rand()%4];/*;*/                    head_pos.x=rand()%COLS;head_pos.
              y=rand()%ROWS;body_append(                    head_pos);/*}#endi*/                    random_food();int pause=0;for(;;
                  ){int c=getch_timeout(100);                   if(c=='\33')game_over(                  );if(c=='p')pause=!pause;if(pause)
                      continue;if(c=='w'||c=='s'||c       =='a'||c=='d')ch=c;screen[/**/                  head_pos.y][head_pos.x]=NONE;switch(ch
                      ){case'w':head_pos.y--;break;       case's':head_pos.y++;break;                     case'a':head_pos.x--;break;case'd'://
                            head_pos.x++;break;default:break;}if(head_pos.x<0||head_pos.y<0||                 head_pos.x>=COLS||head_pos.y>=ROWS)
                              game_over();int ate_food=pos_equal(head_pos,food_pos);if(!ate_food&&snake_tail){      struct Pos tail_pos=/*f#de*/
                              snake_tail->pos;screen[tail_pos.y][tail_pos.x]=NONE;body_remove_tail();}for(struct    BodyElement*part=snake_tail;
                                  part;part=part->next){struct Pos pos=part->pos;screen[pos.y][pos.x]=BODY
                                        ;if(pos_equal(pos,head_pos))game_over();}screen[head_pos.y][/**/
                                        head_pos.x]=BODY;body_append(head_pos);if(ate_food){score++;/**/
                                                random_food();}print_screen();printf("\33[%dA\33["
                                                          "%dD",ROWS+3,COLS+2);}return
                                                          0;}/*fineROWS24#defineCOLS*/
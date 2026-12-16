                                                    #include<stdio.h>/*m){restor*/
                                              #include<stdlib.h>/*e_terminal();_exit*/
                                        #include<time.h>/*(128+signum);}intgetch_timeout(i*/
                                        #ifdef _WIN32/*nttimeout_ms){structtermiosold,new;fd*/
                                    #include<conio.h>/*_setread_fds;structtimevaltv;if(tcgetat*/
                                    #include        <windows.h>/*tr(STDIN_FILENO,&old)!=0)return*/
                                    int/*-*/          getch_timeout(int timeout_ms){clock_t/*1;n*/
                                    /*ew*/            start_time=clock();while(clock()-start_time<
                                    /*=o*/            timeout_ms){if(_kbhit())return _getch();/**/
                                    Sleep(1)          ;}return-1;}/*ld;new.c_lflag&=~(ICANON|ECH*/
                                    #else/*O*/    /*);new.c_cc[VMIN]=0;new.c_cc[VTIME]=0;saved_t*/
                                    #include<signal.h>/*ermios=old;terminal_is_raw=1;if(tcsetatt*/
                                    #include<sys/select.h>/*r(STDIN_FILENO,TCSANOW,&new)!=0){termi*/
                                    #include<termios.h>/*nal_is_raw=0;return-1;}FD_ZERO(&read_fds)*/
                                    #include<unistd.h>/*;FD_SET(STDIN_FILENO,&read_fds);tv.tv_sec=*/
                                                                  static struct termios/*timeout_m*/
                                                                  saved_termios;static volatile/*s*/
                  sig_atomic_t terminal_is_raw=0;static void restore_terminal(void){if(/*/1000;tv.*/    terminal_is_raw)
            {tcsetattr(STDIN_FILENO,TCSANOW,&saved_termios);terminal_is_raw=0;}}static void/*tv_us*/    handle_signal(int//
          signum){restore_terminal();_exit(128+signum);}int getch_timeout(int timeout_ms){struct/**/    termios old,new;fd_set
        read_fds;struct timeval tv;if(tcgetattr(STDIN_FILENO,&old)!=0)return-1;new=old;new.c_lflag&=    ~(ICANON|ECHO);new.c_cc[
      VMIN]=0;new.c_cc[VTIME]=0;saved_termios=old;terminal_is_raw=1;if(tcsetattr(STDIN_FILENO,/*ec*/    TCSANOW,&new)!=0){/*=(ti*/
    terminal_is_raw=0;return-1;}FD_ZERO(&read_fds);FD_SET(STDIN_FILENO,&read_fds);tv.tv_sec=/*meou*/    timeout_ms/1000;tv.tv_usec
    =(timeout_ms%1000)*1000;int result=-1;int ret=select(STDIN_FILENO+1,&read_fds,NULL,NULL,&tv);if(    ret>0){unsigned char ch;if
    (read(STDIN_FILENO,&ch,1)==1)result=ch;}restore_terminal();return result;}/*t_ms%1000)*1000;*/      /*intresult=-1;intret=sele*/
  #endif/*ct(STDIN_FILENO+1,&read_fds,NULL,NULL,&tv);if(ret>0){unsignedcharch;if(read(STDIN_FILE*/      /*NO,&ch,1)==1)result=ch;}*/
  #define ROWS 24/*restore_terminal();returnresult;}#endif#defineROWS24#defineCOLS32enumPixelTyp*/    /*e{NONE,BODY,FOOD};intscree*/
  #define COLS 32/*n[ROWS][COLS];intscore=0;structPos{intx;inty;};structPoshead_pos;structPosfoo*/    /*d_pos;intpos_equal(structPos*/
  enum PixelType{NONE,BODY,FOOD};int screen[ROWS][COLS];int score=0;struct Pos{int x;int y;};         struct Pos head_pos;struct Pos//
food_pos;int pos_equal(struct Pos pos1,struct Pos pos2){return pos1 .x==pos2 .x&&pos1 .y==pos2        .y;}struct BodyElement{struct//
Pos pos;struct BodyElement*next;};struct BodyElement*snake_tail;struct BodyElement*/*pos1,*/        snake_head;void body_append(struct
Pos pos){struct BodyElement*node=malloc(sizeof(*node));if(!node)exit(1);node->pos=pos;            node->next=NULL;if(snake_head){/*s*/
snake_head->next=node;snake_head=node;}                                                         else{snake_head=snake_tail=node;}}void
body_remove_tail(void){if(!snake_tail)                                                      return;struct BodyElement*node=snake_tail;
snake_tail=snake_tail->next;if(!/**/          snake_tail)snake_head=NULL;free(node);}void print_screen(void){printf("score: %d\n",/**/
score);putchar('+');for(int i=0;i<        COLS*2;i++)putchar('-');puts("+");for(int i=0;i<ROWS;i++){putchar('|');for(int j=0;j<COLS;j
++){switch(screen[i][j]){case           NONE:fputs("  ",stdout);break;case BODY:fputs("##",stdout);break;case FOOD:fputs("@@",stdout);
break;}}puts("|");}putchar('+');      for(int i=0;i<COLS*2;i++)putchar('-');puts("+");}void clear_screen(void){for(int i=0;i<ROWS;i++)
  for(int j=0;j<COLS;j++)screen[    i][j]=NONE;}void game_over(void){printf("\33[2J");printf("game over. score: %d\n",score);exit(0);}
  void game_won(void){printf(""     "\33[2J");printf("you win! score: %d\n",score);exit(0);}void random_food(void){struct Pos/*tru*/
  empty_cells[ROWS*COLS];int/**/    empty_count=0;for(int y=0;y<ROWS;y++){for(int x=0;x<COLS;x++){struct Pos cell={x,y};int occupied
    =0;for(struct BodyElement*      part=snake_tail;part;part=part->next){if(pos_equal(part->pos,cell)){occupied=1;break;}}if(!//
    occupied)empty_cells[/*ctP*/    empty_count++]=cell;}}if(empty_count==0){game_won();return;}food_pos=empty_cells[rand()%/*os*/
    empty_count];screen[food_pos    .y][food_pos.x]=FOOD;}int main(void){srand((unsigned)time(NULL));/*pos2){returnpos1.x==pos2.*/
      #ifndef _WIN32/*x&&pos1.*/    /*y==pos2.y;}structBodyElement{structPospos;structBodyElement*next;};structBodyElement*sna*/
        atexit(restore_terminal)    ;signal(SIGINT,handle_signal);signal(SIGTERM,handle_signal);/*ke_tail;structBodyElement**/
        #endif/*snake_head;voi*/    /*dbody_append(structPospos){structBodyElement*node=malloc(sizeof(*node));if(!node)exit(*/
          clear_screen();int ch=    "wasd"[rand()%4];head_pos.x=rand()%COLS;head_pos.y=rand()%ROWS;body_append(head_pos);
              random_food();int     pause=0;for(;;){int c=getch_timeout(100);if(c=='\33')game_over();if(c=='p')pause=!
                                    pause;if(pause)continue;if(c==
                                    'w'||c=='s'||c=='a'||c=='d')ch
                                    =c;screen[head_pos.y][head_pos.x]=NONE;switch(ch){case'w':/*1)*/
                                    head_pos.y--;break;case's':head_pos.y++;break;case'a':head_pos.x
                                    --;break;case'd':head_pos.x++;break;default:break;}if(head_pos.x
                                    <0||head_pos.y<0||head_pos.x>=COLS||head_pos.y>=ROWS)game_over()
                                    ;int ate_food=pos_equal(head_pos,food_pos);if(      !ate_food&&
                                    snake_tail){struct Pos tail_pos=snake_tail->          pos;screen
                                    [tail_pos.y][tail_pos.x]=NONE;/*;node->pos*/          /*=pos;n*/
                                    body_remove_tail();}for(struct BodyElement*           part=/*o*/
                                    snake_tail;part;part=part->next){struct Pos           pos=part
                                    ->pos;screen[pos.y][pos.x]=BODY;if(pos_equal(       pos,/*de*/
                                      head_pos))game_over();}screen[head_pos.y][head_pos.x]=BODY;
                                        body_append(head_pos);if(ate_food){score++;random_food()
                                            ;}print_screen();printf("\33[%dA\33[%dD",ROWS+3,
                                              COLS+2);}return 0;}/*->next=NULL;if(snake_*/
                                                          /*head){snake_head*/
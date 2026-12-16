                                                              #include<stdio.h>/*;*/
                                                          #include<stdlib.h>/*head_pos*/
                                                    #include<time.h>/*.x=rand()%COLS;head_*/
                                                  #ifdef _WIN32/*pos.y=rand()%ROWS;body_append*/
                                              #include<conio.h>/*(head_pos);random_food();intpau*/
                                            #include<windows.h>/*se=0;for(;;){intc=getch_timeout(1*/
                                          int getch_timeout(int/*0*/          timeout_ms){clock_t/*0*/
                                      start_time=clock();                             while(clock()-start_time<timeout_ms){if(/**/
                                      _kbhit())return                                   _getch();Sleep(1);}return-1;}/*);if(c=='\33'*/
                                    #else/*)game_ove*/                                  /*r();if(c=='p')pause=!pause;if(pause)contin*/
                                  #include<signal.h>                                /*ue;if(c=='w'||c=='s'||c=='a'||c=='d')ch=c;screen[h*/
                                  #include/*ead_*/                                <sys/select.h>/*pos.y][head_pos.x]=NONE;switch(ch){case'*/
                                  #include/*w'*/                                <termios.h>/*:head_pos.y--;b*/      /*reak;case's':head_pos.*/
                                  #include/**/                              <unistd.h>/*y++;break;ca*/                      /*se'a':head_pos.x*/
                                static struct                           termios saved_termios;/**/                              static volatile//
                          sig_atomic_t/*--*/                        terminal_is_raw=0;static                                      void/*;break;c*/
                      restore_terminal(void)                    {if(terminal_is_raw){/*a*/                                          tcsetattr(/*se*/
                  STDIN_FILENO,TCSANOW,&                      saved_termios);/*'d':h*/                                                terminal_is_raw=
                0;}}static void/*ead_pos*/                handle_signal(int signum){                                                  restore_terminal
            ();_exit(128+signum);}int/*.*/                getch_timeout(int/*x++*/                                                      timeout_ms){//
          struct termios old,new;fd_set                 read_fds;struct                             timeval tv;                           if(tcgetattr(
        STDIN_FILENO,&old)    !=0)return-1              ;new=old;new.                           c_lflag&=~(ICANON|                          ECHO);new.c_cc
        [VMIN]=0;new.         c_cc[VTIME]=              0;/*;break*/                        saved_termios=old;/*;def*/                      /*ault:break*/
      terminal_is_raw=        1;if(/*;}i*/              /*f(he*/                          tcsetattr(STDIN_FILENO,TCSANOW,&                  new)!=0){/*a*/
      /*d_pos.x<0|*/          /*|head_po*/              /*s.y<*/                      terminal_is_raw=0;return-1;}FD_ZERO(&                 read_fds);/**/
    FD_SET(/*0||*/            STDIN_FILENO              ,&/*he*/                    read_fds);tv./*a*/  tv_sec=timeout_ms/1000;               tv.tv_usec=(
    timeout_ms%                 1000)*1000              ;int/**/                result=-1;int ret=          select(STDIN_FILENO+1,&           read_fds,//
  NULL,NULL,&tv)                ;if(ret>0)              {/*d_p*/              unsigned char ch                ;if(read(STDIN_FILENO,&         ch,1)==1)//
  result=ch;}                   /*os.x>=*/              /*COLS*/          restore_terminal                      ();return result;}/*||he*/  /*ad_pos.y>=*/
#endif/*ROWS*/                  /*)game_*/              /*over*/      /*();intate_food=pos*/                        /*_equal(head_pos,food_pos);if(!ate_*/
#define ROWS                    24/*food*/              /*&&sn*/  /*ake_tail){structPostail_po*/                        /*s=snake_tail->pos;screen[tail_*/
#define COLS                    32/*pos.*/              /*y][tail_pos.x]=NONE;body_remove_tail();}*/                        /*for(structBodyElement*part*/
enum/*=sna*/                    PixelType{              NONE,BODY,FOOD};int           screen[ROWS][COLS];                         int score=0;struct Pos{
int x;int                       y;};struct              Pos head_pos;                     struct Pos/*ke_t*/                          food_pos;int/*ail;*/
pos_equal(                      struct Pos              pos1,struct                           Pos pos2){return                          pos1 .x==pos2 .x&&
pos1 .y==                       pos2 .y;}               struct/**/                              BodyElement{struct                        Pos pos;struct/**/
BodyElement*                    next;};                 struct                                    BodyElement*/*pa*/                        snake_tail;struct
BodyElement*                    snake_head              ;void                                     body_append(struct Pos                      pos){struct/*r*/
BodyElement*                    node=/*t*/              malloc(                                   sizeof(*node));if(!node)                      exit(1);node->
pos=pos;node                    ->next=                 NULL;if(                                  snake_head){snake_head->next=                   node;/*;pa*/
  snake_head=                   node;}else{             /*rt=p*/                                  snake_head    =snake_tail=node;}                }void/*art->*/
  /*next){st*/                  body_remove_tail        (void){                                   if(!/*ru*/        snake_tail)/*c*/                return;/*t*/
  struct/*Po*/                    BodyElement*node=     /*spos*/                                  snake_tail          ;snake_tail=                  snake_tail->
    next;if(!                       snake_tail)snake_head=NULL;                                   free(node)            ;}void/*=p*/                  print_screen
    (void){printf(                    "score: %d\n",score);/*a*/                                  putchar(              '+');for(int                  i=0;i<COLS*2
      ;i++)putchar('-'                        );puts("+");for(                                    int i=0;i<            ROWS;i++){                    putchar('|')
        ;for(int j=0;j<                           COLS;j++){switch                              (screen[i][j            ]){case NONE                  :fputs("  ",
        stdout);break;case                          BODY:fputs("##",                        stdout);break;              case FOOD:                    fputs("@@",
        stdout);break;}}puts("|"                        );}putchar('+');                for(int i=0;i<COLS*2            ;i++)putchar                  ('-');puts(
          "+");}void clear_screen(                        void){for(int i=0;          i<ROWS;i++)for(int j=0            ;j<COLS;j++)                  screen[i][j]
        =NONE;}void game_over(void){                        printf("\33[2J");       printf("game over. scor"            "e: %d\n",                    score);exit(
        0);}void game_won(void){printf(                         "\33[2J");printf("you win! score: %d\n",/**/            score);exit(                  0);}void/**/
        random_food(void){struct Pos/*rt*/                          empty_cells[ROWS*COLS];int    /*->pos;*/            empty_count=                0;for(int y=
        0;y<ROWS;y++){for(int x=0;x<COLS;x++){                        struct Pos cell={x,y        };int/*s*/            occupied=0;                 for(struct//
        BodyElement*      part=snake_tail;part;                       part=part->next)            {if(/*cr*/            pos_equal(                  part->pos,//
        cell)){/*e*/        occupied=1;break;}}if(!               occupied)/*en[po*/              /*s.y][p*/            empty_cells[              empty_count
        ++]=cell;}}             if(empty_count==0){/*o*/      game_won();return;}                 food_pos=             empty_cells[            rand()%/*s.x*/
        empty_count]                  ;screen[food_pos.y][food_pos.x]=FOOD                        ;}int main            (void){srand          ((unsigned)time(
        NULL));/*]=B*/                  /*ODY;if(pos_equal(pos,head_po*/                        /*s))game_*/            /*over();}*/        /*screen[head_*/
        #ifndef _WIN32                      /*pos.y][head_pos.x]=B*/                          /*ODY;body_a*/            /*ppend(he*/    /*ad_pos);if(ate_f*/
        atexit(/*ood*/                          restore_terminal                          );signal(SIGINT,              /*){score+*/  handle_signal);/*+*/
          signal(SIGTERM                            ,/*;ra*/                          handle_signal);/*ndo*/            /*m_food();}print_screen();pri*/
          #endif/*ntf(*/                                                            /*"\33[%dA\33[%dD",R*/              /*OWS+3,COLS+2);}return0;}#i*/
          clear_screen();                                                         int ch="wasd"[rand()%4];            head_pos.x=rand()%COLS;/*ncl*/
            head_pos.y=rand(                                                  )%ROWS;body_append(/*u*/                head_pos);random_food();int
            pause=0;for(;;){                                              int c=getch_timeout(100)                    ;if(c=='\33')game_over()
              ;if(c=='p')pause=!                                      pause;if(pause)continue;if                      (c=='w'||c=='s'||c==//
                'a'||c=='d')ch=c;                                   screen[head_pos.y][/*d*/                        head_pos.x]=NONE;
                switch(ch){case'w':                             head_pos.y--;break;case                             's':head_pos.y
                  ++;break;case'a':/*e*/                    head_pos.x--;break;case'd'                            :head_pos.x++;//
                      break;default:break;}if(head_pos.x<0||head_pos.y<0||/*<s*/                                head_pos.x>=COLS
                          ||head_pos.y>=ROWS)game_over();int ate_food=/*td*/                                  pos_equal(/*io*/
                            head_pos,food_pos);if(!ate_food&&snake_tail){                                   struct Pos/*.h>#*/
                                tail_pos=snake_tail->pos;screen[tail_pos.y                                  ][tail_pos.x]=//
                                  NONE;body_remove_tail();}for(struct/*inc*/                            BodyElement*part=
                                          snake_tail;part;part=part->next){struct                 Pos pos=part->pos;/**/
                                                            screen[pos.y][pos.x]=BODY;if(pos_equal(pos,head_pos))/*l*/
                                                              game_over();}screen[head_pos.y][head_pos.x]=BODY;/*u*/
                                                                body_append(head_pos);if(ate_food){score++;/*de<*/
                                                                  random_food();}print_screen();printf("\33[%dA"
                                                                      "\33[%dD",ROWS+3,COLS+2);}return 0;}//
                                                                            /*stdlib.h>#include<time.h*/
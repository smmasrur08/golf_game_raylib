#include "raylib.h"
#include "raymath.h"
#include<math.h>
#include<stdio.h>
#define screen_menu 0
#define screen_game 3
#define screen_about 1
#define screen_game_2 4
#define screen_game_3 5
#define screen_game_4 6
#define screen_game_5 7
#define screen_win 2
#define screen_help 11
#define screen_lose 10
#define screen_name_entry 8
#define screen_leaderboard 9
#define WIDTH 1400
#define HEIGHT 800
#define gravity 1200
#define maxspeed 1000
#define p_f 20.00
#define sand_p_f 0.5
#define factor 0.5
//#define last_level 0
#define MAX_NAME_LEN 16
#define LEADERBOARD_SIZE 5

int gg=0;

char playerName[MAX_NAME_LEN + 1] = ""; 
int nameLetterCount = 0;
int totalScore=0;
bool frommenu=true;
typedef struct {
    char name[MAX_NAME_LEN + 1];
    int score;
} LeaderboardEntry;
LeaderboardEntry leaderboard[LEADERBOARD_SIZE];
int leaderboardCount = 0;
int level = 0;
int hitpass=0;
bool isNewHighScore = false;
int unlock2=0,unlock3=0,unlock4=0,unlock5=0;

    Vector2 startboxpos={20,571};
    Vector2 endpos={0,0};
    Vector2 startpos = {70,10};
    

    Vector2 position;
    Vector2 speed={0,0};
    Vector2 g={0,gravity};
    int current_screen;
    int temp_screen;
    int last_level=0;

        void SaveLeaderboard(){
    FILE *file = fopen("leaderboard.txt", "w");
    if (file == NULL) {
        return;
    }
    for (int i = 0; i < leaderboardCount; i++) {
        fprintf(file,"%s %d\n", leaderboard[i].name, leaderboard[i].score);
    }
    fclose(file);
} 

    void AddScoreToLeaderboard(const char *name, int score){
    // Finding where this score belongs
    int insertAt = leaderboardCount;
    for (int i = 0; i < leaderboardCount; i++) {
        if (score > leaderboard[i].score) {
            insertAt = i;
            break;
        }
    }
    if (leaderboardCount < LEADERBOARD_SIZE || insertAt < LEADERBOARD_SIZE) {
        int shiftFrom = (leaderboardCount < LEADERBOARD_SIZE) ? leaderboardCount : LEADERBOARD_SIZE - 1;
        for (int i = shiftFrom; i > insertAt; i--) {
            leaderboard[i] = leaderboard[i - 1];
        }
        TextCopy(leaderboard[insertAt].name, name);
        leaderboard[insertAt].score = score;
        if (leaderboardCount < LEADERBOARD_SIZE) {
            leaderboardCount++;
        }
    }
    SaveLeaderboard();
}
void LoadLeaderboard(){
    FILE *file = fopen("leaderboard.txt", "r");
    if (file == NULL) {
        leaderboardCount = 0;
        return;
    }
    leaderboardCount = 0;
    while (leaderboardCount < LEADERBOARD_SIZE &&
           fscanf(file, "%s %d", leaderboard[leaderboardCount].name, &leaderboard[leaderboardCount].score) == 2) {
        leaderboardCount++;
    }
    fclose(file);
}

//void showprojectile();
void speed_reduction(float *a,float  *b, float scale){
    *a=*a*scale;
    *b=*b*scale*-1;
    if(fabs(*a)<20){
        *a=0;
    }
    if (fabs(*b)<20)
    {
        *b=0;
    }
    
}
int coll(Rectangle ballrec, Rectangle wall){
    float overlapLeft   = (ballrec.x + ballrec.width) - wall.x;
    float overlapRight  = (wall.x + wall.width) - ballrec.x;
    float overlapTop    = (ballrec.y + ballrec.height) - wall.y;
    float overlapBottom = (wall.y + wall.height) - ballrec.y;

    float minimum;
    float minimum2=(overlapBottom<overlapTop?overlapBottom:overlapTop);
    minimum2=(minimum2<overlapLeft?minimum2:overlapLeft);
    minimum=(minimum2<overlapRight?minimum2:overlapRight);
    if(minimum==overlapLeft){
        return 1;
    }
    else if(minimum==overlapBottom){
        return 2;
    }
    else if(minimum==overlapRight){
        return 3;
    }
    else if(minimum==overlapTop){
        return 4;
    }
    else{
        return 0;
    }
}
void collcal(Rectangle ballrec, Rectangle obstacle){
    if(CheckCollisionRecs(ballrec, obstacle)){
    int result=coll(ballrec,obstacle);
    if(result==1){
                position.x = obstacle.x - ballrec.width;
                speed_reduction(&speed.y,&speed.x, factor);
            }
        else if(result==2){
                position.y=obstacle.y+ballrec.height+obstacle.height;
                speed_reduction(&speed.x,&speed.y,factor);
            }
            else if(result==3){
                position.x=obstacle.x+obstacle.width;
                speed_reduction(&speed.y,&speed.x, factor);
            }
            else if(result==4){
                position.y=obstacle.y-0.1;
                speed_reduction(&speed.x,&speed.y, factor);
            }

        }
}
    void trianglecal(Rectangle ballrec, Vector2 a, Vector2 b, Vector2 c){
    Vector2 center = { ballrec.x + ballrec.width/2, ballrec.y + ballrec.height/2 };
    float radius = ballrec.width/2;

    Vector2 edgeStart, edgeEnd, third;
    int check = 0;

    if(CheckCollisionCircleLine(center, radius, a,b)){
        check=1; edgeStart=a; edgeEnd=b; third=c;
    }
    else if(CheckCollisionCircleLine(center, radius, b,c)){
        check=2; edgeStart=b; edgeEnd=c; third=a;
    }
    else if(CheckCollisionCircleLine(center, radius, c,a)){
        check=3; edgeStart=c; edgeEnd=a; third=b;
    }

    if(check==0) return; 

    Vector2 edge = Vector2Subtract(edgeEnd, edgeStart);
    Vector2 normal = Vector2Normalize((Vector2){ -edge.y, edge.x });
    if(Vector2DotProduct(normal, Vector2Subtract(third, edgeStart)) > 0){
        normal = Vector2Scale(normal, -1);
    }

    speed = Vector2Reflect(speed, normal);
    speed = Vector2Scale(speed, factor); 
    Vector2 ab = Vector2Subtract(edgeEnd, edgeStart);
    float t = Vector2DotProduct(Vector2Subtract(center, edgeStart), ab) / Vector2DotProduct(ab, ab);
    if(t<0) t=0;
    if(t>1) t=1;
    Vector2 closest = Vector2Add(edgeStart, Vector2Scale(ab, t));

    
    float penetration = radius - Vector2Distance(center, closest);
    if(penetration>0){
        position = Vector2Add(position, Vector2Scale(normal, penetration));
    }

    
    if(Vector2DotProduct(speed, normal) < 0){
        speed = Vector2Reflect(speed, normal);
        speed = Vector2Scale(speed, factor);
    }
}
void sandcal(Rectangle sand, Rectangle ballrec){
    if(CheckCollisionRecs(sand, ballrec)){
        int result=4;
        if(coll(ballrec, sand)==4){
            speed.y*=0.1*-1;
            speed.x*=0.7;
        }
    }
}
void snowcal(Rectangle sand, Rectangle ballrec){
    if(CheckCollisionRecs(sand, ballrec)){
        int result=4;
        if(coll(ballrec, sand)==4){
            position.y = sand.y - 0.1;
            speed.y*=0.8*-1;
        }
    }
}
void grasscal(Rectangle grass, Rectangle ballrec){
    if(CheckCollisionRecs(grass, ballrec)){
        if(coll(ballrec, grass)){
            speed.y*=0.6;
            speed.x*=0.7;
        }
    }
}
void watercal(Rectangle water, Rectangle ballrec){
    if(CheckCollisionRecs(water, ballrec)){
       current_screen=screen_lose;
    }
}


int main(void){
    InitWindow(WIDTH,HEIGHT, "game");
    InitAudioDevice(); 
    LoadLeaderboard();
    SetTargetFPS(60);
    Music bgMusic = LoadMusicStream("Golf_bgm.mp3");
    Sound winsound = LoadSound("win_sound.mp3");
    Sound losesound = LoadSound("losemusic.mp3");
    Sound errorsound = LoadSound("error.mp3");
    bool musicOn = true;   
    PlayMusicStream(bgMusic); 

    


    float ground=5.0*HEIGHT*(1/7.0);
    float w=60,h=107;
    int score=0;
    current_screen=screen_menu;
    int fresh_click=0;
    
    position=startboxpos;
    Vector2 speed_input=Vector2Zero();
    Vector2 origin = {0,0};

    Texture2D ball;
    ball=LoadTexture("golf.png");
    Texture2D menu_bg;
    menu_bg=LoadTexture("menu_bg.png");
    //Texture2D l1_bg;
    //l1_bg=LoadTexture("level_1_bg.png");
    Texture2D block;
    block=LoadTexture("block.f.png");
    Texture2D sky_bg;
    sky_bg=LoadTexture("sky.f.png");
    Texture2D flag;
    flag=LoadTexture("flag_2.png");
    Texture2D icesky;
    icesky=LoadTexture("ice_sky_2.png");
    Texture2D lock;
    lock=LoadTexture("lock.png");
    Texture2D code;
    code=LoadTexture("code.png");
    Texture2D cup;
    cup=LoadTexture("golf_cup_2.png");
    Texture2D lava_bg;
    lava_bg=LoadTexture("lava_bg.png");
    Texture2D win_col;
    win_col=LoadTexture("win_col.png");
    Texture2D masrur;
    Texture2D shofikul;
    masrur=LoadTexture("masrur_f.png");
    shofikul=LoadTexture("shofikul.png");
    float* ptspdx= &speed.x;
    float* ptspdy=&speed.y;
    float speedf;
    int test_case=-1;
    int hit=0;
    int star_point=0;
    Vector2 trailpos[30]={0}; 
    
    int status=0;
    //position=startpos;
    
    while(!WindowShouldClose()){
        BeginDrawing();
        ClearBackground(GetColor(0xA0FFA0FF));
        
        UpdateMusicStream(bgMusic);       
        SetMusicVolume(bgMusic, musicOn ? 1.0 : 0.0);
        float dt=GetFrameTime();
        
        Rectangle play_button_rec={1000,100, 250,50};
        Rectangle exit_button_rec={10,700, 180,50};
        Rectangle about_button_rec={10,600, 180,50};
        Rectangle music_button={10,540, 180,50};
        Rectangle help_button={10,480, 180,50};
        Rectangle play_level_2_rec={1000, 200,250,50};
        Rectangle play_level_3_rec={1000, 300,250,50};
        Rectangle play_level_4_rec={1000, 400,250,50};
        Rectangle play_level_5_rec={1000, 500,250,50};
        Rectangle leaderboard_button_rec={10,50,250,50};
        Vector2 T_1_a={300,400};
        Vector2 T_1_b={300,500};
        Vector2 T_1_c={400,600};
        


        if(current_screen==screen_menu){
            frommenu=true;
            float bgW = (menu_bg.width > 0) ? (float)menu_bg.width : (float)WIDTH;
            float bgH = (menu_bg.height > 0) ? (float)menu_bg.height : (float)HEIGHT;
            DrawText(TextFormat("menu_bg: %d x %d, id=%d", menu_bg.width, menu_bg.height, menu_bg.id), 10, 700, 20, RED);
            Rectangle src={0.0,0.0,(float)bgW, (float)bgH};
            Rectangle dest={0.0,0.0,(float)WIDTH,(float)HEIGHT};
            Vector2 origin={0,0};

            Rectangle source={0.0,0.0,lock.width, lock.height};
            

            DrawTexturePro(menu_bg, src, dest, origin, 0.0, WHITE);
            if(CheckCollisionPointRec(GetMousePosition(), music_button)){
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                    musicOn = !musicOn; 
                }
            }
            if(CheckCollisionPointRec(GetMousePosition(), play_button_rec)){
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                current_screen=screen_name_entry;
                level=1;
                //fresh_click=1;
                playerName[0] = '\0';                  
               nameLetterCount = 0;
               totalScore=0;
               isNewHighScore = false;
                }
            }
            else if(CheckCollisionPointRec(GetMousePosition(), exit_button_rec)){
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                    break;
                }
            }
            else if(CheckCollisionPointRec(GetMousePosition(), about_button_rec)){
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                current_screen=screen_about;
                }
            }
            else if(CheckCollisionPointRec(GetMousePosition(), help_button)){
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                current_screen=screen_help;
                }
            }
            else if(CheckCollisionPointRec(GetMousePosition(), play_level_2_rec)){    
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                if(unlock2){
                    level=2;
                current_screen=screen_name_entry;
                //fresh_click=1;
                playerName[0] = '\0';
                nameLetterCount = 0;
                totalScore=0;
               isNewHighScore = false;
                }
                else{
                    PlaySound(errorsound);
                }
            }
            }
            else if(CheckCollisionPointRec(GetMousePosition(), play_level_3_rec)){
                
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                if(unlock3){
                    level=3;
                current_screen=screen_name_entry;
                //fresh_click=1;
               playerName[0] = '\0';                  
               nameLetterCount = 0;
               totalScore=0;
               isNewHighScore = false;
                }
                else{
                    PlaySound(errorsound);
                }
                }
            }
            else if(CheckCollisionPointRec(GetMousePosition(), play_level_4_rec)){
                
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                if(unlock4){
                    level=4;
                current_screen=screen_name_entry;
                //fresh_click=1;
               playerName[0] = '\0';                  
               nameLetterCount = 0;
               totalScore=0;
               isNewHighScore = false;
                }
                else{
                    PlaySound(errorsound);
                }
                }
            }
            else if(CheckCollisionPointRec(GetMousePosition(), play_level_5_rec)){
                
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                if(unlock5){
                    level=5;
                current_screen=screen_name_entry;
                //fresh_click=1;
               playerName[0] = '\0';                  
               nameLetterCount = 0;
               totalScore=0;
               isNewHighScore = false;
                }
                else{
                    PlaySound(errorsound);
                }
                }
            }

            else if(CheckCollisionPointRec(GetMousePosition(), leaderboard_button_rec)){
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                current_screen=screen_leaderboard;
                }
            }
            Vector2 mousePos = GetMousePosition();
            DrawText("GOLF", 470, 150 ,70, GetColor(0xFFFFFFFF));
            DrawText("PRO", 670, 150 ,70, GetColor(0xF2C14EFF));
            bool startHovered = CheckCollisionPointRec(mousePos, play_button_rec);
            bool exitHovered = CheckCollisionPointRec(mousePos, exit_button_rec);
            bool aboutHovered = CheckCollisionPointRec(mousePos, about_button_rec);
            bool level2Hovered = CheckCollisionPointRec(mousePos, play_level_2_rec);
            bool level3Hovered = CheckCollisionPointRec(mousePos, play_level_3_rec);
            bool level4Hovered = CheckCollisionPointRec(mousePos, play_level_4_rec);
            bool level5Hovered = CheckCollisionPointRec(mousePos, play_level_5_rec);
            bool leaderboardHovered = CheckCollisionPointRec(mousePos, leaderboard_button_rec);
            bool musicHovered = CheckCollisionPointRec(mousePos, music_button);
            bool helpHovered = CheckCollisionPointRec(mousePos, help_button);
            Color startColor = startHovered ? LIME : GetColor(0x123B2AFF);
            Color exitColor = exitHovered ? RED : GetColor(0x123B2AFF);
            Color aboutColor = aboutHovered ? BLUE : GetColor(0x123B2AFF);
            Color musicColor = musicHovered ? GetColor(0x123B2AFF) : (musicOn ? DARKGREEN : MAROON);
            Color level2Color = level2Hovered ? LIME : GetColor(0x123B2AFF);
            Color level3Color = level3Hovered ? LIME : GetColor(0x123B2AFF);
            Color level4Color = level4Hovered ? LIME : GetColor(0x123B2AFF);
            Color level5Color = level5Hovered ? LIME : GetColor(0x123B2AFF);
            Color helpColor = helpHovered ? LIME : GetColor(0x123B2AFF);
            Color leaderboardColor = leaderboardHovered ? LIME : GetColor(0x123B2AFF);
            DrawRectangleRec(play_button_rec, startColor);
            DrawRectangleLinesEx(play_button_rec,3,GetColor(0xE7B84BFF));
            DrawText("PLAY: Level_1", 1010,110,30,GetColor(0xFFF4D6FF));
            DrawRectangleRec(exit_button_rec, exitColor);
            DrawRectangleLinesEx(exit_button_rec,3,GetColor(0xE7B84BFF));
            DrawText("EXIT:)",50,710,30,GetColor(0xFFF4D6FF ));
            DrawRectangleRec(about_button_rec, aboutColor);
            DrawRectangleLinesEx(about_button_rec,3,GetColor(0xE7B84BFF));
            DrawText("ABOUT",50,610,30,GetColor(0xFFF4D6FF ) );
            DrawRectangleRec(leaderboard_button_rec, leaderboardColor);
            DrawRectangleLinesEx(leaderboard_button_rec,3,GetColor(0xE7B84BFF));
            DrawText("Hall Of FAME", leaderboard_button_rec.x + 20, leaderboard_button_rec.y + 10, 30, GetColor(0xFFF4D6FF ));
            DrawRectangleRec(music_button, musicColor);
            DrawRectangleLinesEx(music_button,3,GetColor(0xE7B84BFF));
            DrawRectangleRec(help_button, helpColor);
            DrawRectangleLinesEx(help_button,3,GetColor(0xE7B84BFF));
            DrawText("HELP", help_button.x+20, help_button.y+10, 30, GetColor(0xFFF4D6FF ));
            DrawText(musicOn ? "MUSIC: ON" : "MUSIC: OFF", 23,550,25,GetColor(0xFFF4D6FF));
            DrawRectangleRec(play_level_2_rec, level2Color);
            DrawRectangleLinesEx(play_level_2_rec,3,GetColor(0xE7B84BFF));
            DrawText("LEVEL 2", play_level_2_rec.x+20, play_level_2_rec.y+10, 30, GetColor(0xFFF4D6FF ));
            DrawRectangleRec(play_level_3_rec, level3Color);
            DrawRectangleLinesEx(play_level_3_rec,3,GetColor(0xE7B84BFF));
            DrawText("LEVEL 3", play_level_3_rec.x+20, play_level_3_rec.y+10, 30, GetColor(0xFFF4D6FF ));
            DrawRectangleRec(play_level_4_rec, level4Color);
            DrawRectangleLinesEx(play_level_4_rec,3,GetColor(0xE7B84BFF));
            DrawText("LEVEL 4", play_level_4_rec.x+20, play_level_4_rec.y+10, 30, GetColor(0xFFF4D6FF ));
            DrawRectangleRec(play_level_5_rec, level5Color);
            DrawRectangleLinesEx(play_level_5_rec,3,GetColor(0xE7B84BFF));
            DrawText("LEVEL 5", play_level_5_rec.x+20, play_level_5_rec.y+10, 30, GetColor(0xFFF4D6FF ));

            if(!unlock2){
                Rectangle dst={1200,210,30,30};
                Vector2 org={0,0};
                DrawTexturePro(lock,source,dst,org, 0.0,WHITE);
            }
            if(!unlock3){
                Rectangle dst={1200,310,30,30};
                Vector2 org={0,0};
                DrawTexturePro(lock,source,dst,org, 0.0,WHITE);
            }
            if(!unlock4){
                Rectangle dst={1200,410,30,30};
                Vector2 org={0,0};
                DrawTexturePro(lock,source,dst,org, 0.0,WHITE);
            }
            if(!unlock5){
                Rectangle dst={1200,510,30,30};
                Vector2 org={0,0};
                DrawTexturePro(lock,source,dst,org, 0.0,WHITE);
            }
        }

        if (current_screen == screen_name_entry) {


            float bgW = (menu_bg.width > 0) ? (float)menu_bg.width : (float)WIDTH;
            float bgH = (menu_bg.height > 0) ? (float)menu_bg.height : (float)HEIGHT;
            DrawText(TextFormat("menu_bg: %d x %d, id=%d", menu_bg.width, menu_bg.height, menu_bg.id), 10, 700, 20, RED);
            Rectangle src={0.0,0.0,(float)bgW, (float)bgH};
            Rectangle dest={0.0,0.0,(float)WIDTH,(float)HEIGHT};
            Vector2 origin={0,0};

            DrawTexturePro(menu_bg, src,dest, origin, 0.0,WHITE);


            totalScore=0;
    DrawText("Enter your name:", WIDTH/2 - 150, HEIGHT/2 - 100, 30, BLACK);
    Rectangle nameBox = { WIDTH/2 - 150, HEIGHT/2 - 40, 300, 50 };
    DrawRectangleRec(nameBox, RAYWHITE);
    DrawRectangleLinesEx(nameBox, 2, GOLD);
    DrawText(playerName, nameBox.x + 10, nameBox.y + 12, 25, BLACK);
    if (((int)(GetTime() * 2) % 2) == 0) {
        int textWidth = MeasureText(playerName, 25);
        DrawText("_", nameBox.x + 10 + textWidth, nameBox.y + 12, 25, BLACK);
    }
    int key = GetCharPressed();
    while (key > 0) {
        if ((key >= 32) && (key <= 125) && (nameLetterCount < MAX_NAME_LEN)) {
            playerName[nameLetterCount] = (char)key;
            nameLetterCount++;
            playerName[nameLetterCount] = '\0';   
        }
        key = GetCharPressed();   
    }

    if (IsKeyPressed(KEY_BACKSPACE) && nameLetterCount > 0) {
        nameLetterCount--;
        playerName[nameLetterCount] = '\0';
    }

    Rectangle confirmBtn = { WIDTH/2 - 100, HEIGHT/2 + 40, 200, 50 };
    bool confirmHovered = CheckCollisionPointRec(GetMousePosition(), confirmBtn);
    DrawRectangleRec(confirmBtn, confirmHovered ? BLUE : DARKGREEN);
    DrawText("CONFIRM", confirmBtn.x + 45, confirmBtn.y + 12, 22, WHITE);

    if (IsKeyPressed(KEY_ENTER)||(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), confirmBtn))) {
        if (nameLetterCount > 0) {  

            if((frommenu && level==1) || (!frommenu && temp_screen==1)) current_screen = screen_game;
            else if((frommenu && level==2) || (!frommenu && temp_screen==2)) current_screen = screen_game_2;
            else if((frommenu && level==3) || (!frommenu && temp_screen==3)) current_screen = screen_game_3;
            else if((frommenu && level==4) || (!frommenu && temp_screen==4)) current_screen = screen_game_4;
            else if((frommenu && level==5) || (!frommenu && temp_screen==5)) current_screen = screen_game_5;
            fresh_click = 1;
            position = (Vector2){ 10, ground }; 
            speed = Vector2Zero();
        }
    }
    }
      
if (current_screen == screen_leaderboard) {

    DrawText("LEADERBOARD", WIDTH/2 - 150, 60, 40, BLACK);

    int rowWidth = 500;
    int rowHeight = 55;
    int startY = 150;
    int gap = 15;

    Color rowColors[LEADERBOARD_SIZE] = { RED, LIGHTGRAY, ORANGE, SKYBLUE, SKYBLUE };
    
    for (int i = 0; i < leaderboardCount; i++) {

        Rectangle row = { WIDTH/2 - rowWidth/2, startY + i * (rowHeight + gap), rowWidth, rowHeight };

        Color rowColor = (i < 3) ? rowColors[i] : SKYBLUE;
        DrawRectangleRec(row, rowColor);
        DrawRectangleLinesEx(row, 2, BLACK);   
        DrawText(TextFormat("%d.", i + 1), row.x + 15, row.y + 15, 25, BLACK);
        DrawText(leaderboard[i].name, row.x + 60, row.y + 15, 25, BLACK);

        const char *scoreText = TextFormat("%d", leaderboard[i].score);
        int scoreWidth = MeasureText(scoreText, 25);
        DrawText(scoreText, row.x + rowWidth - scoreWidth - 20, row.y + 15, 25, BLACK);
    }

    Rectangle backBtn = { WIDTH/2 - 100, startY + LEADERBOARD_SIZE * (rowHeight + gap) + 20, 200, 50 };
    bool backHovered = CheckCollisionPointRec(GetMousePosition(), backBtn);

    DrawRectangleRec(backBtn, backHovered ? BLACK : DARKBLUE);
    DrawText("BACK", backBtn.x + 75, backBtn.y + 12, 22, WHITE);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), backBtn)) {
        current_screen = screen_menu;
        frommenu = true;
    }
}


        if(current_screen==screen_win){
                        float bgW = (menu_bg.width > 0) ? (float)menu_bg.width : (float)WIDTH;
            float bgH = (menu_bg.height > 0) ? (float)menu_bg.height : (float)HEIGHT;
        Rectangle panel = { WIDTH/2 - 400, HEIGHT/2 - 250, 800, 500 };
                    Rectangle src={0.0,0.0,(float)bgW, (float)bgH};
            Rectangle dest={0.0,0.0,WIDTH,HEIGHT};
            Vector2 origin={0,0};

            DrawTexturePro(menu_bg, src, dest, origin, 0.0, WHITE);


        //PlaySound(winsound);
         DrawRectangleRec(panel, GetColor(0x164C35E6)); 
         
         Rectangle sr={0.0,0.0,win_col.width,win_col.height};
         Rectangle ds={220,120,330,570};
         Rectangle ds1={850,120,330,570};
         DrawTexturePro(win_col, sr, ds, origin, 0.0, GetColor(0xFFFFFFE6));
        DrawTexturePro(win_col, sr, ds1, origin, 0.0, GetColor(0xFFFFFFE6));
         DrawRectangleLinesEx(panel, 3, GetColor(0xF4C542));              
         if(isNewHighScore){
         DrawText("New High Score!", panel.x + 300, panel.y + 10, 25, GOLD);
        //isNewHighScore = false;
         }
         DrawText("You Won!", panel.x + 300, panel.y + 40, 35, GetColor(0xFEE378FF));
         DrawText(TextFormat("Score: %d", totalScore), panel.x + 300, panel.y + 80, 30, WHITE);
         int displayedHighScore = (leaderboardCount > 0) ? leaderboard[0].score : 0;
        if (isNewHighScore) {
            displayedHighScore = totalScore;
        }
                if(leaderboardCount > 0) {  
            DrawText(TextFormat("High Score: %d", displayedHighScore), panel.x + 300, panel.y + 115, 25, RED);
        }
            Rectangle newGameBtn = { panel.x + 300, panel.y + 150, 200, 50 };
            Rectangle exitBtn   = { panel.x + 300, panel.y + 360, 200, 50 };
            Rectangle menuBtn = {panel.x + 300, panel.y + 290, 200,50};
            Rectangle next_button={panel.x + 300, panel.y + 220, 200,50};
           //if(!last_level){ Rectangle next_button={panel.x + 300, panel.y + 220, 200,50};}
            if(last_level) {Rectangle exitBtn = {panel.x + 300, panel.y + 290, 200,50};}
            if(last_level) {Rectangle menuBtn = {panel.x + 300, panel.y + 220, 200,50};}

            Vector2 mousePos = GetMousePosition();
            bool newGameHovered = CheckCollisionPointRec(mousePos, newGameBtn);
            bool exitHovered = CheckCollisionPointRec(mousePos, exitBtn);
            bool menuHovered = CheckCollisionPointRec(mousePos, menuBtn);
            bool nextHovered = CheckCollisionPointRec(mousePos, next_button);

            DrawRectangleRec(newGameBtn, newGameHovered ? DARKGREEN : GetColor(0x123B2AFF));
            DrawRectangleRec(exitBtn, exitHovered ? RED : GetColor(0x123B2AFF));
            DrawRectangleRec(menuBtn, menuHovered ? DARKGREEN : GetColor(0x123B2AFF));
           if(!last_level) DrawRectangleRec(next_button, nextHovered ? DARKGREEN : GetColor(0x123B2AFF));
            DrawText("REPLAY", newGameBtn.x + 57, newGameBtn.y + 12, 20, WHITE);
            DrawText("EXIT", exitBtn.x + 75, exitBtn.y + 12, 20, RAYWHITE);
            DrawText("MENU", menuBtn.x + 75, menuBtn.y + 12, 20, RAYWHITE);
            if(hitpass==1) DrawText("HOLE IN ONE", 550,100,50,GOLD);  
            if(!last_level) DrawText("NEXT LEVEL", next_button.x + 28, next_button.y + 12, 20, RAYWHITE);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (CheckCollisionPointRec(mousePos, newGameBtn)) {
                    AddScoreToLeaderboard(playerName, totalScore);
                    frommenu=false;
                    current_screen=screen_name_entry;
                     playerName[0] = '\0';                  
                     nameLetterCount = 0;
                     hitpass=0;
                     

                    status=0;
                    hit=0;
                    score=0;
                      test_case=-1;
                      star_point=0;
                      fresh_click=1; 
                     speed=Vector2Zero();  
                     position= startboxpos;           
        }
        if(!last_level){
        if (CheckCollisionPointRec(mousePos, next_button)) {
            hitpass=0;
                    if(temp_screen==1){
                        current_screen=screen_game_2;
                        //position = (Vector2){ 10, ground }; 
                        score=0;
                    }  
                    else if(temp_screen==2){
                        current_screen=screen_game_3;
                        position = (Vector2){ 10, ground }; 
                        score=0;
                    }
                    else if(temp_screen==3){
                        current_screen=screen_game_4;
                        position = (Vector2){ 10, ground }; 
                        score=0;
                    }
                    else if(temp_screen==4){
                        current_screen=screen_game_5;
                        position = (Vector2){ 10, ground }; 
                        score=0;
                    }
                    else{
                        current_screen=screen_menu;
                        score=0;
                    }
                    status=0;
                    hit=0;
                    //score=0;
                    test_case=-1;
                    star_point=0;
                    fresh_click=1; 
                    speed=Vector2Zero();  
                    //position= startboxpos;           
        }}
        if(CheckCollisionPointRec(mousePos, menuBtn)) {
            AddScoreToLeaderboard(playerName, totalScore);
            current_screen=screen_menu;
            score=0;
            // status=0;
            // hit=0;
            // score=0;
            // test_case=-1;
            // star_point=0;
            // speed=Vector2Zero();  
             position=startboxpos;           
        }
        if(CheckCollisionPointRec(mousePos, exitBtn)) {
            break;   
        }
        }
        }
        if(current_screen==screen_lose){
            float bgW = (menu_bg.width > 0) ? (float)menu_bg.width : (float)WIDTH;
            float bgH = (menu_bg.height > 0) ? (float)menu_bg.height : (float)HEIGHT;
        Rectangle panel = { WIDTH/2 - 400, HEIGHT/2 - 250, 800, 500 };
                    Rectangle src={0.0,0.0,(float)bgW, (float)bgH};
            Rectangle dest={0.0,0.0,WIDTH,HEIGHT};
            Vector2 origin={0,0};

            DrawTexturePro(menu_bg, src, dest, origin, 0.0, WHITE);
            

         DrawRectangleRec(panel, GetColor(0xB21E2CAA));     
         DrawRectangleLinesEx(panel, 3, BLACK);              

         DrawText("You Lost!", panel.x + 300, panel.y + 30, 30, GOLD);
         DrawText(TextFormat("Score: %d", totalScore), panel.x + 300, panel.y + 80, 30, WHITE);
            Rectangle newGameBtn = { panel.x + 300, panel.y + 150, 200, 50 };
            Rectangle exitBtn   = { panel.x + 300, panel.y + 220, 200, 50 };
            Rectangle menuBtn = {panel.x + 300, panel.y + 290, 200,50};
            Vector2 mousePos = GetMousePosition();
            bool startHovered = CheckCollisionPointRec(mousePos, newGameBtn);
            bool exitHovered = CheckCollisionPointRec(mousePos, exitBtn);
            bool menuHovered = CheckCollisionPointRec(mousePos, menuBtn);
            Color exitColor = exitHovered ? RED : GetColor(0x123B2AFF);; 
            Color newGameColor = startHovered ? DARKGREEN : GetColor(0x123B2AFF);;
            Color menuColor = menuHovered ? DARKGREEN : GetColor(0x123B2AFF);
            DrawRectangleRec(newGameBtn, newGameColor);
            DrawRectangleRec(exitBtn, exitColor);
            DrawRectangleRec(menuBtn, menuColor);
            DrawText("NEW GAME", newGameBtn.x + 30, newGameBtn.y + 12, 20, WHITE);
            DrawText("EXIT", exitBtn.x + 85, exitBtn.y + 12, 20, WHITE);
            DrawText("MENU", menuBtn.x + 75, menuBtn.y + 12, 20, RAYWHITE);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (CheckCollisionPointRec(mousePos, newGameBtn)) {
                    frommenu=false;
                    AddScoreToLeaderboard(playerName, totalScore);
                    current_screen=screen_name_entry;
                     playerName[0] = '\0';                  
                    nameLetterCount = 0;
                    /*if (temp_screen==1)current_screen = screen_game;   
                   else if(temp_screen==2)current_screen = screen_game_2;
                   else if(temp_screen==3)current_screen = screen_game_3;
                   else if(temp_screen==4)current_screen = screen_game_4;
                   else if(temp_screen==5)current_screen = screen_game_5;
                    */
                   status=0;
                    hit=0;
                    score=0;
                    test_case=-1;
                    star_point=0;
                    fresh_click=1;
                    speed=Vector2Zero();  
                    position.x=startboxpos.x;
                    position.y=startboxpos.y;           
        }
        if(CheckCollisionPointRec(mousePos, menuBtn)) {
            AddScoreToLeaderboard(playerName, totalScore);
            current_screen=screen_menu;
            status=0;
            hit=0;
            //score=0;
            test_case=-1;
            fresh_click=1;
            star_point=0;
            speed=Vector2Zero();  
            position=startboxpos;           
        }
        if(CheckCollisionPointRec(mousePos, exitBtn)) {
            break;   
        }
    }

        }

        if(current_screen==screen_about){
            float bgW = (menu_bg.width > 0) ? (float)menu_bg.width : (float)WIDTH;
            float bgH = (menu_bg.height > 0) ? (float)menu_bg.height : (float)HEIGHT;
            DrawText(TextFormat("menu_bg: %d x %d, id=%d", menu_bg.width, menu_bg.height, menu_bg.id), 10, 700, 20, RED);
            Rectangle src={0.0,0.0,(float)bgW, (float)bgH};
            Rectangle dest={0.0,0.0,(float)WIDTH,(float)HEIGHT};
            Vector2 origin={0,0};

            Rectangle srcm={0.0,0.0,masrur.width, masrur.height};
            Rectangle destm={500,320,100,100};
            Rectangle srcs={0.0,0.0,shofikul.width, shofikul.height};
            Rectangle dests={650,320,100,100};
            
            

            /*float bgWW = (code.width > 0) ? (float)code.width : (float)WIDTH;
            float bgHH = (code.height > 0) ? (float)code.height : (float)HEIGHT;
            DrawText(TextFormat("menu_bg: %d x %d, id=%d", menu_bg.width, menu_bg.height, menu_bg.id), 10, 700, 20, RED);
            Rectangle srcc={0.0,0.0,(float)bgWW, (float)bgHH};
            Rectangle destt={1300,50.0,100.0,500.0};
            */
            
            DrawTexturePro(menu_bg, src, dest, origin, 0.0, WHITE);
            DrawTexturePro(masrur, srcm, destm, origin, 0.0, WHITE);
            DrawTexturePro(shofikul, srcs, dests, origin, 0.0, WHITE);
            //DrawTexturePro(code, srcc, destt, origin, 0.0, GetColor(0xFFFFFFA0));
            DrawText("GOLF IS FUN!", 550, 100,50,GetColor(0xF4C430FF));
            DrawText("BUT MAKING IT IS MORE!!!", 400, 200,50,GetColor(0xFFF4D6FF));
            DrawText("CREDIT:", 500,280,30,GetColor(0x0B6623FF));
            DrawText("MASRUR\n2505038", 500,450,27,GetColor(0x0B6623FF));
            DrawText("ATTRIBUTION", 1000,500,20,BLACK);
            DrawText("SOUND EFFECT__ \"ARTLIST\"", 1000,550,20,BLACK);
            DrawText("BG_images__ \"OpenGameArt.com\"", 1000,600,20,BLACK);
            DrawText("Developed for CSE 102 Project", 500,600,20,BLACK);
            DrawText("Special Thanks to Ramon Santamaria", 500,650,20,BLACK);
            Rectangle back_menu={100,700,100,50};
            DrawRectangleRec(back_menu, GetColor(0x0B6623FF));
            DrawRectangleLinesEx(back_menu,3,GetColor(0xFAFAF7FF));
            DrawText("<-", 127,703,50,BLACK);
            DrawText("SHOFIKUL\n2505051", 640, 450,27,GetColor(0x0B6623FF));
            if(CheckCollisionPointRec(GetMousePosition(), back_menu)){
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                current_screen=screen_menu;
                }
            }

        }
        if(current_screen==screen_help){
            float bgW = (menu_bg.width > 0) ? (float)menu_bg.width : (float)WIDTH;
            float bgH = (menu_bg.height > 0) ? (float)menu_bg.height : (float)HEIGHT;
            DrawText(TextFormat("menu_bg: %d x %d, id=%d", menu_bg.width, menu_bg.height, menu_bg.id), 10, 700, 20, RED);
            Rectangle src={0.0,0.0,(float)bgW, (float)bgH};
            Rectangle dest={0.0,0.0,(float)WIDTH,(float)HEIGHT};
            Vector2 origin={0,0};

            Rectangle source={0.0,0.0,lock.width, lock.height};

            /*float bgWW = (code.width > 0) ? (float)code.width : (float)WIDTH;
            float bgHH = (code.height > 0) ? (float)code.height : (float)HEIGHT;
            DrawText(TextFormat("menu_bg: %d x %d, id=%d", menu_bg.width, menu_bg.height, menu_bg.id), 10, 700, 20, RED);
            Rectangle srcc={0.0,0.0,(float)bgWW, (float)bgHH};
            Rectangle destt={1300,50.0,100.0,500.0};
            */
            
            DrawTexturePro(menu_bg, src, dest, origin, 0.0, WHITE);
            
            DrawText("GOLF is all fun. Here is how to play", 300,100,50,BLACK);
            DrawText("Step 1: Click on the ball, pull it backwards\nStep 2: Check the projected path,\n\t\t\t and release to shoot.",500,200,30,BLACK);
            DrawText("Your ultimate target is to hit the flagged hole. \nGOOD luck!", 500, 400, 30,BLACK);
            DrawText("Try to hit HOLE IN ONE. \nevery additional hit costs you points.", 500,320,30,BLACK);
            DrawText("Warning: Dying or restarting or going back to menu resets your progress. \n So, be careful.", 500,ground-100,10,BLACK);
            Rectangle back_menu={100,700,100,50};
            DrawRectangleRec(back_menu, GetColor(0x0B6623FF));
            DrawRectangleLinesEx(back_menu,3,GetColor(0xFAFAF7FF));
            DrawText("<-", 127,703,50,BLACK);
            if(CheckCollisionPointRec(GetMousePosition(), back_menu)){
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                current_screen=screen_menu;
                }
            }

        }

        for(int i=29;i>=0;i--){
            trailpos[i]=trailpos[i-1];
        }
        
        if(current_screen==screen_game){
            if(last_level){last_level=0;}
        if(status){
            temp_screen=1;
        speed=Vector2Add(speed, Vector2Scale(g, dt));
        position=Vector2Add(position, Vector2Scale(speed, dt));
        }
        ClearBackground(GetColor(0x72B5E3FF));
        float bgW = (sky_bg.width > 0) ? (float)sky_bg.width : (float)WIDTH;
            float bgH = (sky_bg.height > 0) ? (float)sky_bg.height : (float)HEIGHT;
            //DrawText(TextFormat("menu_bg: %d x %d, id=%d", menu_bg.width, menu_bg.height, menu_bg.id), 10, 700, 20, RED);
            Rectangle src={0.0,0.0,(float)bgW, -(float)bgH};
            Rectangle dist={0.0,0.0,(float)WIDTH,(float)HEIGHT};
            Vector2 origin={0,0};
            Vector2 flag21={WIDTH-165,ground-40};
            Vector2 flag22={WIDTH-140, ground-50};
            Vector2 flag23={WIDTH-165,ground-60};
            DrawText("SCREEN 2 ACTIVE", 10, 100, 20, RED); 
            DrawTexturePro(sky_bg, src, dist, origin, 0.0, WHITE);
        
        if (position.y>ground){
            position.y=ground;
            speed_reduction(ptspdx, ptspdy, factor);
            
        }
        if(position.y<0){
            position.y=0;
            speed_reduction(ptspdx, ptspdy,factor);
        }
        if(fabs(speed.x)<5 ){
                speed.x=0;
            }
        if(fabs(speed.y)<20){
                speed.y=0;
            }
        if(position.x<0){
            position.x=0;
            speed.x=-speed.x*factor;
        }
        else if(position.x> WIDTH-20){
            position.x=WIDTH-20;
            speed.x=-speed.x*factor;
        }
        if(IsKeyPressed(KEY_K)){
            speed.x=0;
            speed.y=0;
        }
        /*if(IsKeyDown(KEY_LEFT)){
            speed.x=-maxspeed;
        }
        if(IsKeyDown(KEY_RIGHT)){
            speed.x=maxspeed;
        }
        if(IsKeyDown(KEY_UP)){
            speed.y=-maxspeed;
        }
        if(IsKeyDown(KEY_DOWN)){
            speed.y=maxspeed;
        }*/
        Rectangle obstacle3={300,ground-70, 150,70};
        Rectangle obstacle8={530,ground-70, 150,70};
        Rectangle obstacle6={450,ground-200, 80,200};
        Rectangle last_obstacle={WIDTH-200,ground-50,200,50};
        Rectangle obstacle11={1000,ground-150, 80,150};
        Rectangle obstacle12={WIDTH-200, ground-100, 100,100};
        Rectangle ballrec = {position.x, position.y - 30, 30, 30};
        Rectangle startbox={startboxpos.x,startboxpos.y, 50,10};
        Rectangle goal={WIDTH-300,ground-1, 70,20};
        Rectangle dest_f={WIDTH-270, ground-61, 30,60};
        Rectangle src_f={0,0, flag.width, flag.height};
        Rectangle star={650,ground-150,30,30}; 
        Rectangle sand_1={500,ground-1, 100,10};
        
        Vector2 t1a={300,ground-70};
        Vector2 t1b={200,ground};
        Vector2 t1c={300,ground};
        Vector2 flag11={WIDTH-265,ground-40};
        Vector2 flag12={WIDTH-240, ground-50};
        Vector2 flag13={WIDTH-265,ground-60};
        //Vector2 flagstand1pos={WIDTH-230,ground-130};

        Vector2 t2a={450,ground-140};
        Vector2 t2b={340,ground-70};
        Vector2 t2c={450, ground-70};

        Vector2 t3a={450+80,ground-140};
        Vector2 t3b={530,ground-70};
        Vector2 t3c={620, ground-70};

        Vector2 t4a={WIDTH-100,ground-100};
        Vector2 t4b={WIDTH-100,ground};
        Vector2 t4c={WIDTH, ground};

        Vector2 t5a={680,ground-70};
        Vector2 t5b={680,ground};
        Vector2 t5c={780, ground};

        collcal(ballrec, startbox);
        collcal(ballrec, obstacle3);
        collcal(ballrec, obstacle8);
        collcal(ballrec, obstacle6);
        collcal(ballrec, obstacle11);
        collcal(ballrec, obstacle12);
        collcal(ballrec, last_obstacle);
        sandcal(sand_1, ballrec);
        char r='r';
        trianglecal(ballrec, t1a,t1b,t1c);
        trianglecal(ballrec, t2a,t2b,t2c);
        trianglecal(ballrec, t3a,t3b,t3c);
        trianglecal(ballrec, t4a,t4b,t4c);
        trianglecal(ballrec, t5a,t5b,t5c);

        if(speed.x==0 && speed.y==0){
            if(speed.x==0 && speed.y==0){
                    if(fresh_click){
                if(IsMouseButtonUp(MOUSE_BUTTON_LEFT)){
                    fresh_click = 0;
                    }
                }
                else{
                if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
        Vector2 mouse = GetMousePosition();
        Vector2 spd = Vector2Scale(Vector2Subtract(position, mouse), p_f);

        if(spd.x>maxspeed) spd.x=maxspeed;
        else if(spd.x<-maxspeed) spd.x=-maxspeed;
        if(spd.y>maxspeed) spd.y=maxspeed;
        else if(spd.y<-maxspeed) spd.y=-maxspeed;

        Vector2 prpos = position;
        prpos.x=prpos.x+15;;
        prpos.y-=15;
        float timegap = dt;       

            for(int i=0; i<100; i++){
                    spd = Vector2Add(spd, Vector2Scale(g, timegap));
                    prpos = Vector2Add(prpos, Vector2Scale(spd, timegap));
                    DrawCircle(prpos.x, prpos.y, 3, BLACK);
                }
            }          
        if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
            endpos=GetMousePosition();
            startpos = position;
            test_case++;

            speed_input= Vector2Subtract(startpos,endpos);
            speed_input=Vector2Scale(speed_input, p_f);
            if(CheckCollisionRecs(ballrec, sand_1)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            
            //speed_input=Vector2Scale(speed_input, 1.5);
            speed=Vector2Add(speed, speed_input);
            if(speed.x>maxspeed){
                speed.x=maxspeed;
            }
            else if(speed.x<-maxspeed){
                speed.x=-maxspeed;
            }
            if(speed.y>maxspeed){
                speed.y=maxspeed;
            }
            else if(speed.y<-maxspeed){
                speed.y=-maxspeed;
            }
            status++;
            hit++;
            hitpass++;
                }
            }
        }

    }
        if(star_point==0){
            //DrawRectangleRec(star, GetColor(0xD4AF37FF));
            //DrawText("star", star.x+3,star.y+3,7, WHITE);
        }
        if(CheckCollisionRecs(ballrec, star)){
            star_point=1;
        }
        trailpos[0].x=position.x+15;
        trailpos[0].y=position.y-15;

        float srms=sqrt(pow(speed.x,2)+ pow(speed.y,2));

        if(CheckCollisionRecs(ballrec, goal)){
            if(coll(ballrec, goal)==4 && speed.x<=150){
                gg++;
                score=100-(hit*20);
                hit=0;
                speed=Vector2Zero();
                position.x=startbox.x;
                position.y=startbox.y;
                status=0;
                
            }
        }
        for(int i=0;i<30;i++){
            if ((trailpos[i].x != 0.0f) || (trailpos[i].y != 0.0f)){
                float ratio=(float) (30-i)/30;
                float trail_radius=8*ratio;
                DrawCircleV(trailpos[i],trail_radius, SKYBLUE );
            }
        }
        
        if(gg){
             PlaySound(winsound);
              totalScore+=score;
             isNewHighScore = (leaderboardCount == 0) || (totalScore > leaderboard[0].score);
            //AddScoreToLeaderboard(playerName, score); 
            current_screen=screen_win;
            unlock2=1;
            status=0;
            hit=0;
            //score=0;
            test_case=-1;
            gg=0;
            star_point=0;
            position.x=10;
            position.y=ground;
        }
        

        
        Rectangle source={0,0,ball.width, ball.height};
        Rectangle dest={position.x,position.y-30,30,30};
        Rectangle groundrec={0,ground, WIDTH,HEIGHT-ground};
        //Rectangle flagstand1={WIDTH-270,ground-60,5,60};
        DrawText(TextFormat("hit: %d ", hit), 10,30,10,BLACK);
        
        Rectangle srce={0,0,block.width, block.height};
        Rectangle dst={obstacle6.x,obstacle6.y,80,200};
        Rectangle dst2={obstacle11.x,obstacle11.y,80,150};
        DrawRectangleLinesEx(obstacle6, 50, BLACK);
        DrawRectangleLinesEx(obstacle11, 50, BLACK);

        
        
        if(hit>=6){
            PlaySound(losesound);
            totalScore+=score;
            //musicOn = false;
            //AddScoreToLeaderboard(playerName, totalScore);
            DrawText("you failed", 100,200,7,BLACK);
            current_screen=screen_lose;
            //score=0;
        }
        DrawRectangleRec(groundrec, GetColor(0x64351CFF));
        
        DrawLineEx((Vector2){0, ground+5}, (Vector2){WIDTH, ground+5}, 10.0f, GetColor(0xA6C356FF));
        DrawTexturePro(ball, source, dest, origin, 0.0, WHITE);
        //DrawText("congo!", 190,200, 50, LIGHTGRAY);
        DrawRectangleRec(startbox, GetColor(0x5F9638FF));
        DrawRectangleRec(obstacle3, GetColor(0x5F9638FF));
        DrawRectangleRec(obstacle8, GetColor(0x5F9638FF));
        DrawRectangleRec(obstacle11, GetColor(0x5F9638FF));
        DrawRectangleRec(obstacle6, GetColor(0x5F9638FF));
        DrawRectangleRec(obstacle12, GetColor(0x5F9638FF));
        DrawRectangleRec(last_obstacle, GetColor(0x5F9638FF));
        //DrawRectangleRec(flagstand1,BLACK);
        //DrawRectangleRec(sand_1, GetColor(0xDEB887FF));
        DrawTriangle(t1a,t1b,t1c, GetColor(0x5F9638FF));
        DrawTriangle(t2a,t2b,t2c, GetColor(0x5F9638FF));
        DrawTriangle(t3a,t3b,t3c, GetColor(0x5F9638FF));
        DrawTriangle(t4a,t4b,t4c, GetColor(0x5F9638FF));
        DrawTriangle(t5a,t5b,t5c, GetColor(0x5F9638FF));

        //DrawTriangle(flag11, flag12, flag13, RED);
        DrawTexturePro(block, srce, dst, origin, 0.0, WHITE);
        DrawTexturePro(block, srce, dst2, origin, 0.0, WHITE);
        DrawTexturePro(flag, src_f,dest_f, origin, 0,WHITE);
        if(test_case==0){
            if(!IsMouseButtonPressed(KEY_K)){ 
            //DrawText("Press K to start", 100, 300,20,BLACK);
        }}
        /*if(score){
            DrawText("HOLE IN ONE!!!", 400,40,30,BLACK);
        }*/
        DrawRectangleLinesEx(startbox, 3, BLACK);
        DrawRectangleRec(goal, BLACK);
        DrawRectangleLinesEx(goal, 3,RED);
        DrawText(TextFormat("initial %f & %f, final %f & %f", position.x,position.y, endpos.x,endpos.y),10,10,10,BLACK);
        DrawText(TextFormat("speed is %f & %f", speed.x, speed.y),20, 20, 10, BLACK );
        DrawText(TextFormat("score: %d", score), 30,40,20,RED);
    }

    if(current_screen==screen_game_2){
        if(last_level)last_level=0;
        //position = (Vector2){ 10, ground };
        float bgW = (sky_bg.width > 0) ? (float)sky_bg.width : (float)WIDTH;
            float bgH = (sky_bg.height > 0) ? (float)sky_bg.height : (float)HEIGHT;
            //DrawText(TextFormat("menu_bg: %d x %d, id=%d", menu_bg.width, menu_bg.height, menu_bg.id), 10, 700, 20, RED);
            Rectangle src={0.0,0.0,(float)bgW, -(float)bgH};
            Rectangle dst={0.0,0.0,(float)WIDTH,(float)HEIGHT};
            Vector2 origin={0,0};
            Vector2 flag21={WIDTH-165,ground-40};
            Vector2 flag22={WIDTH-140, ground-50};
            Vector2 flag23={WIDTH-165,ground-60};
            DrawText("SCREEN 2 ACTIVE", 10, 100, 20, RED); 
            DrawTexturePro(sky_bg, src, dst, origin, 0.0, WHITE); 
        if(status){
            temp_screen=2; 
        speed=Vector2Add(speed, Vector2Scale(g, dt));
        position=Vector2Add(position, Vector2Scale(speed, dt));
         
        }
        if (position.y>ground){
            position.y=ground;
            speed_reduction(ptspdx, ptspdy, factor);
            
        }
        if(position.y<0){
            position.y=0;
            speed_reduction(ptspdx, ptspdy,factor);
        }
        /*if (position.y==startboxpos.y && (position.x>startboxpos.x && position.x<startboxpos.y+50)){
            position.y=HEIGHT;
            speed_reduction(ptspdx,ptspdy, factor);
            
        }*/
        if(fabs(speed.x)<5 ){
                speed.x=0;
            }
        if(fabs(speed.y)<20){
                speed.y=0;
            }
        if(position.x<0){
            position.x=0;
            speed.x=-speed.x;
        }
        else if(position.x> WIDTH-20){
            position.x=WIDTH-20;
            speed.x=-speed.x*factor;
        }
        /*if(IsKeyPressed(KEY_K)){
            speed.x=0;
            speed.y=0;
        }
        if(IsKeyDown(KEY_LEFT)){
            speed.x=-maxspeed;
        }
        if(IsKeyDown(KEY_RIGHT)){
            speed.x=maxspeed;
        }
        if(IsKeyDown(KEY_UP)){
            speed.y=-maxspeed;
        }
        if(IsKeyDown(KEY_DOWN)){
            speed.y=maxspeed;
        }*/
        Color grass = GetColor(0x5F9638FF);
        Color dirt  = GetColor(0x64351CFF);
        Color sand  = GetColor(0xDEB887FF);
        Color rock  = GetColor(0x8C8C8CFF);

        Rectangle obstacle1={900,200, 80,150};
        Rectangle obstacle2={700,300, 80,195};
        Rectangle obstacle3={900,350, 200,60};
        Rectangle obstacle4={500,130, 80,180};
        Rectangle obstacle5={380,250,120,60};
        Rectangle obstacle6={750-120,ground-80, 150,80};
        Rectangle obstacle7={1100,170, 170,50};
        Rectangle obstacle8={1270,170, 50,150};
        Rectangle flagstand2={WIDTH-170,ground-60,5,60};

        Vector2 t1a={750-120,ground-80};
        Vector2 t1b={750-250,ground};
        Vector2 t1c={750-120,ground};


        Rectangle ballrec = {position.x, position.y - 30, 30, 30};
        Rectangle startbox={10,ground, 50,10};
        Rectangle goal={1200,ground-1, 70,20};
        Rectangle star={300,70,30,30}; 
        Rectangle source={0,0,ball.width, ball.height};
        Rectangle dest={position.x,position.y-30,30,30};
        Rectangle groundrec={0,ground, WIDTH,HEIGHT-ground};
        Rectangle sand_1={800-20,ground-1, 100,20};
        Rectangle sand_2={900+80,350-1, 70,20};
        Rectangle sand_3={1280,ground-1, 100,30};
        Rectangle dest_f={1200, ground-61, 30,60};
        Rectangle src_f={0,0, flag.width, flag.height};
        
        
        DrawText(TextFormat("hit: %d ", hit), 10, 30,10,BLACK);
        DrawRectangleRec(groundrec, GetColor(0x014B43FF));
        
        //DrawText("congo!", 190,200, 50, LIGHTGRAY);
        DrawRectangleRec(startbox, BLUE);
        DrawRectangleRec(obstacle1, rock);
        DrawRectangleRec(obstacle2, rock);
        DrawRectangleRec(obstacle3, rock);
        DrawRectangleRec(obstacle4, rock);
        DrawRectangleRec(obstacle5, rock);
        DrawRectangleRec(obstacle6, grass);
        DrawRectangleRec(obstacle7, rock);
        DrawRectangleRec(obstacle8, rock);
        DrawRectangleRec(sand_1, GetColor(0xDEB887FF));
        DrawRectangleRec(sand_2, GetColor(0xDEB887FF));
        DrawRectangleRec(sand_3, GetColor(0xDEB887FF));
        //DrawRectangleRec(flagstand2,BLACK);
        DrawRectangleLinesEx(obstacle1, 3,BLACK);
        DrawRectangleLinesEx(obstacle2, 3,BLACK);
        DrawRectangleLinesEx(obstacle3, 3,BLACK);
        DrawRectangleLinesEx(obstacle4, 3,BLACK);
        DrawRectangleLinesEx(obstacle5, 3,BLACK);
        //DrawRectangleLinesEx(obstacle6, 3,BLACK);
        DrawRectangleLinesEx(obstacle7, 3,BLACK);
        DrawRectangleLinesEx(obstacle8, 3,BLACK);
        DrawTriangle(t1a,t1b,t1c, grass);
        //DrawTriangle(flag21,flag22,flag23,RED);

        

        collcal(ballrec, startbox);
        collcal(ballrec, obstacle1);
        collcal(ballrec, obstacle2);
        collcal(ballrec, obstacle3);
        collcal(ballrec, obstacle4);
        collcal(ballrec, obstacle5);
        collcal(ballrec, obstacle6);
        collcal(ballrec, obstacle7);
        collcal(ballrec, obstacle8);
        sandcal(sand_1,ballrec);
        sandcal(sand_2, ballrec);
        sandcal(sand_3, ballrec);

        trianglecal(ballrec, t1a,t1b,t1c);

        if(speed.x==0 && speed.y==0){
            if(speed.x==0 && speed.y==0){
                    if(fresh_click){
                if(IsMouseButtonUp(MOUSE_BUTTON_LEFT)){
                    fresh_click = 0;
                    }
                }
                else{
                if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
        Vector2 mouse = GetMousePosition();
        Vector2 spd = Vector2Scale(Vector2Subtract(position, mouse), p_f);

        if(spd.x>maxspeed) spd.x=maxspeed;
        else if(spd.x<-maxspeed) spd.x=-maxspeed;
        if(spd.y>maxspeed) spd.y=maxspeed;
        else if(spd.y<-maxspeed) spd.y=-maxspeed;

        Vector2 prpos = position;
        prpos.x=prpos.x+15;;
        prpos.y-=15;
        float timegap = dt;       

            for(int i=0; i<100; i++){
                    spd = Vector2Add(spd, Vector2Scale(g, timegap));
                    prpos = Vector2Add(prpos, Vector2Scale(spd, timegap));
                    DrawCircle(prpos.x, prpos.y, 3, BLACK);
                }
            }          
        if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
            endpos=GetMousePosition();
            startpos = position;
            test_case++;
            

            speed_input= Vector2Subtract(startpos,endpos);
            speed_input=Vector2Scale(speed_input, p_f);
            if(CheckCollisionRecs(ballrec, sand_1)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            if(CheckCollisionRecs(ballrec, sand_2)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            if(CheckCollisionRecs(ballrec, sand_3)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            //speed_input=Vector2Scale(speed_input, 1.5);
            speed=Vector2Add(speed, speed_input);
            if(speed.x>maxspeed){
                speed.x=maxspeed;
            }
            else if(speed.x<-maxspeed){
                speed.x=-maxspeed;
            }
            if(speed.y>maxspeed){
                speed.y=maxspeed;
            }
            else if(speed.y<-maxspeed){
                speed.y=-maxspeed;
            }
            status++;
            hit++;
            hitpass++;
                }
            }
        }

    }
        if(star_point==0){
            //DrawRectangleRec(star, RED);
            //DrawText("star", star.x+3,star.y+3,7, WHITE);
        }
        if(CheckCollisionRecs(ballrec, star)){
            star_point=1;
        }
        trailpos[0].x=position.x+15;
        trailpos[0].y=position.y-15;

        float srms=sqrt(pow(speed.x,2)+ pow(speed.y,2));

        if(CheckCollisionRecs(ballrec, goal)){
            if(coll(ballrec, goal)==4 && srms<=700){
                score=150-(hit*15);
                hit=0;
                speed=Vector2Zero();
                position.x=10;
                position.y=ground;
                status=0;
                gg++;
            }
        }
        for(int i=0;i<30;i++){
            if ((trailpos[i].x != 0.0f) || (trailpos[i].y != 0.0f)){
                float ratio=(float) (30-i)/30;
                float trail_radius=8*ratio;
                DrawCircleV(trailpos[i],trail_radius, SKYBLUE );
            }
        }
            DrawTexturePro(flag, src_f,dest_f, origin, 0,WHITE);
        DrawTexturePro(ball, source, dest, origin, 0.0, WHITE);
        if(gg){
            PlaySound(winsound);
            totalScore+=score; 
            isNewHighScore = (leaderboardCount == 0) || (totalScore > leaderboard[0].score);
            current_screen=screen_win;
            unlock3=1;
            //AddScoreToLeaderboard(playerName, score);
            status=0;
            hit=0;
            gg=0;
            test_case=-1;
            //score=0;
            star_point=0;
        }
        

        
        
        
        
        if(hit>=9){
            PlaySound(losesound);
            totalScore+=score;
           // musicOn = false;
           //AddScoreToLeaderboard(playerName, score);  
            DrawText("you failed", 100,200,7,BLACK);
            current_screen=screen_lose;
            //score=0;
        }
        
        //if(speed.x==0 && speed.y==0){
        //}
        //DrawText("HOLE IN ONE!!!", 400,40,30,BLACK);
        DrawRectangleLinesEx(startbox, 3, BLACK);
        DrawRectangleRec(goal, BLACK);
        DrawRectangleLinesEx(goal, 3,RED);
        DrawText(TextFormat("initial %f & %f, final %f & %f", position.x,position.y, endpos.x,endpos.y),10,10,10,BLACK);
        DrawText(TextFormat("speed is %f & %f", speed.x, speed.y),20, 20, 10, BLACK );
        DrawText(TextFormat("score: %d", score), 30,40,20,RED);
    }
    if(current_screen==screen_game_4){
        if(last_level)last_level=0;
        float bgW = (sky_bg.width > 0) ? (float)sky_bg.width : (float)WIDTH;
            float bgH = (sky_bg.height > 0) ? (float)sky_bg.height : (float)HEIGHT;
            //DrawText(TextFormat("menu_bg: %d x %d, id=%d", menu_bg.width, menu_bg.height, menu_bg.id), 10, 700, 20, RED);
            Rectangle src={0.0,0.0,(float)bgW, -(float)bgH};
            Rectangle dst={0.0,0.0,(float)WIDTH,(float)HEIGHT};
            Vector2 origin={0,0};
            Vector2 flag31={WIDTH-165,110};
            Vector2 flag32={WIDTH-140, 100};
            Vector2 flag33={WIDTH-165,90};
          
            DrawText("SCREEN 2 ACTIVE", 10, 100, 20, RED); 
            DrawTexturePro(sky_bg, src, dst, origin, 0.0, WHITE);
        if(status){
            temp_screen=4;
        speed=Vector2Add(speed, Vector2Scale(g, dt));
        position=Vector2Add(position, Vector2Scale(speed, dt));
        }
        if (position.y>ground){
            position.y=ground;
            speed_reduction(ptspdx, ptspdy, factor);
            
        }
        if(position.y<0){
            position.y=0;
            speed_reduction(ptspdx, ptspdy,factor);
        }
        /*if (position.y==startboxpos.y && (position.x>startboxpos.x && position.x<startboxpos.y+50)){
            position.y=HEIGHT;
            speed_reduction(ptspdx,ptspdy, factor);
            
        }*/
        if(fabs(speed.x)<5 ){
                speed.x=0;
            }
        if(fabs(speed.y)<20){
                speed.y=0;
            }
        if(position.x<0){
            position.x=0;
            speed.x=-speed.x;
        }
        else if(position.x> WIDTH-20){
            position.x=WIDTH-20;
            speed.x=-speed.x*factor;
        }
        /*if(IsKeyPressed(KEY_K)){
            speed.x=0;
            speed.y=0;
        }
        if(IsKeyDown(KEY_LEFT)){
            speed.x=-maxspeed;
        }
        if(IsKeyDown(KEY_RIGHT)){
            speed.x=maxspeed;
        }
        if(IsKeyDown(KEY_UP)){
            speed.y=-maxspeed;
        }
        if(IsKeyDown(KEY_DOWN)){
            speed.y=maxspeed;
        }*/
        Rectangle obstacle1={1000,350, 150,30};
        Rectangle obstacle2={750,450, 150,30};
        Rectangle obstacle3={500,200, 100,30};
        Rectangle obstacle4={300,70, 30,100};
        Rectangle obstacle5={500,HEIGHT-ground-150,30,150};
        Rectangle obstacle6={1120,120, 80,70};
        Rectangle obstacle7={1200,170, 70,20};
        Rectangle obstacle8={1270,120, 10,70};
        Rectangle obstacle9={500,ground-200, 30,200};
        Rectangle obstacle10={200,400,100,30};
        Rectangle obstacle11={700,300,150,30};
        Rectangle obstacle12={820,200, 30,100};
        Rectangle flagstand3={WIDTH-170,90,5,60};
        Rectangle dest_f={WIDTH-200, 150-60, 30,60};
        Rectangle src_f={0,0, flag.width, flag.height};

        Rectangle ballrec = {position.x, position.y - 30, 30, 30};
        Rectangle startbox={10,ground, 50,10};
        Rectangle goal={WIDTH-200,150, 70,20};
        Rectangle star={300,70,30,30}; 
        Rectangle source={0,0,ball.width, ball.height};
        Rectangle dest={position.x,position.y-30,30,30};
        Rectangle groundrec={0,ground, WIDTH,HEIGHT-ground};
        Rectangle sand_1={500-100,ground-1, 100,30};
        Rectangle sand_2={900,ground-1, 100,30};
        Rectangle sand_3={1280,ground-1, 100,30};
        Rectangle grass_1={530,ground-20,100,21};
        Rectangle water_1={100,ground-1, 100,40};
        
        
        DrawText(TextFormat("hit: %d ", hit), 10, 30,10,BLACK);
        DrawRectangleRec(groundrec, GetColor(0x014B43FF));
        
        //DrawText("congo!", 190,200, 50, LIGHTGRAY);
        DrawRectangleRec(startbox, BLUE);
        DrawRectangleRec(obstacle1, GetColor(0xF4A261FF));
        DrawRectangleRec(obstacle2, GetColor(0xF4A261FF));
        DrawRectangleRec(obstacle3, GetColor(0x1976A8FF));
        DrawRectangleRec(obstacle4, GetColor(0x1976A8FF));
        DrawRectangleRec(obstacle5, GetColor(0x1976A8FF));
        DrawRectangleRec(obstacle6, GetColor(0x1976A8FF));
        DrawRectangleRec(obstacle7, GetColor(0x1976A8FF));
        DrawRectangleRec(obstacle8, GetColor(0x1976A8FF));
        DrawRectangleRec(obstacle9, GetColor(0x1976A8FF));
        DrawRectangleRec(obstacle10, GetColor(0xF4A261FF));
        DrawRectangleRec(obstacle11, GetColor(0x1976A8FF));
        DrawRectangleRec(obstacle12, GetColor(0x1976A8FF));
        DrawRectangleRec(sand_1, GetColor(0xDEB887FF)); 
        DrawRectangleRec(sand_2, GetColor(0xDEB887FF));
        DrawRectangleRec(sand_3, GetColor(0xDEB887FF));
        //DrawRectangleRec(flagstand3, BLACK);
        //DrawTriangle(flag31,flag32,flag33,RED);
        
        //DrawRectangleRec(water_1, BLUE);

        

        collcal(ballrec, startbox);
        collcal(ballrec, obstacle1);
        collcal(ballrec, obstacle2);
        collcal(ballrec, obstacle3);
        collcal(ballrec, obstacle4);
        collcal(ballrec, obstacle5);
        collcal(ballrec, obstacle6);
        collcal(ballrec, obstacle7);
        collcal(ballrec, obstacle8);
        collcal(ballrec, obstacle9);
        collcal(ballrec, obstacle10);
        collcal(ballrec, obstacle11);
        collcal(ballrec, obstacle12);
        sandcal(sand_1,ballrec);
        sandcal(sand_2, ballrec);
        sandcal(sand_3, ballrec);
        grasscal(grass_1, ballrec);
        //watercal(water_1, ballrec);

        if(speed.x==0 && speed.y==0){
            if(speed.x==0 && speed.y==0){
                    if(fresh_click){
                if(IsMouseButtonUp(MOUSE_BUTTON_LEFT)){
                    fresh_click = 0;
                    }
                }
                else{
                if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
        Vector2 mouse = GetMousePosition();
        Vector2 spd = Vector2Scale(Vector2Subtract(position, mouse), p_f);

        if(spd.x>maxspeed) spd.x=maxspeed;
        else if(spd.x<-maxspeed) spd.x=-maxspeed;
        if(spd.y>maxspeed) spd.y=maxspeed;
        else if(spd.y<-maxspeed) spd.y=-maxspeed;

        Vector2 prpos = position;
        prpos.x=prpos.x+15;;
        prpos.y-=15;
        float timegap = dt;       

            for(int i=0; i<100; i++){
                    spd = Vector2Add(spd, Vector2Scale(g, timegap));
                    prpos = Vector2Add(prpos, Vector2Scale(spd, timegap));
                    DrawCircle(prpos.x, prpos.y, 3, BLACK);
                }
            }          
        if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
            endpos=GetMousePosition();
            startpos = position;
            test_case++;
            

            speed_input= Vector2Subtract(startpos,endpos);
            speed_input=Vector2Scale(speed_input, p_f);
            if(CheckCollisionRecs(ballrec, sand_1)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            if(CheckCollisionRecs(ballrec, sand_2)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            if(CheckCollisionRecs(ballrec, sand_3)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            //speed_input=Vector2Scale(speed_input, 1.5);
            speed=Vector2Add(speed, speed_input);
            if(speed.x>maxspeed){
                speed.x=maxspeed;
            }
            else if(speed.x<-maxspeed){
                speed.x=-maxspeed;
            }
            if(speed.y>maxspeed){
                speed.y=maxspeed;
            }
            else if(speed.y<-maxspeed){
                speed.y=-maxspeed;
            }
            status++;
            hit++;
            hitpass++;
                }
            }
        }

    }
        if(star_point==0){
            //DrawRectangleRec(star, RED);
            //DrawText("star", star.x+3,star.y+3,7, WHITE);
        }
        if(CheckCollisionRecs(ballrec, star)){
            star_point=1;
        }
        trailpos[0].x=position.x+15;
        trailpos[0].y=position.y-15;

        float srms=sqrt(pow(speed.x,2)+ pow(speed.y,2));

        if(CheckCollisionRecs(ballrec, goal)){
            if(coll(ballrec, goal)==4 && srms<=700){
                score=150-(hit*15);
                hit=0;
                speed=Vector2Zero();
                position.x=10;
                position.y=ground;
                gg++;
                status=0;
                
            }
        }
        for(int i=0;i<30;i++){
            if ((trailpos[i].x != 0.0f) || (trailpos[i].y != 0.0f)){
                float ratio=(float) (30-i)/30;
                float trail_radius=8*ratio;
                DrawCircleV(trailpos[i],trail_radius, SKYBLUE );
            }
        }
                        DrawTexturePro(flag, src_f,dest_f, origin, 0,WHITE);
        DrawTexturePro(ball, source, dest, origin, 0.0, WHITE);
        DrawRectangleRec(grass_1, GetColor(0x3A5F3AFF));
        if(gg){
            PlaySound(winsound);
            totalScore+=score;
            isNewHighScore = (leaderboardCount == 0) || (totalScore > leaderboard[0].score);
            current_screen=screen_win;
            unlock5=1;
            //AddScoreToLeaderboard(playerName, score);   
            status=0;
            hit=0;
            gg=0;
            test_case=-1;
            //score=0;
            star_point=0;
        }
        

        
        
        
        
        if(hit>=12){
            PlaySound(losesound);
            totalScore+=score;
           // musicOn = false;
           //AddScoreToLeaderboard(playerName, score);
            DrawText("you failed", 100,200,7,BLACK);
            current_screen=screen_lose;
            //score=0;
        }
        /*if(score && hit==1){
            DrawText("HOLE IN ONE!!!", 400,40,30,BLACK);
        }*/
        //if(speed.x==0 && speed.y==0){
        //}
        //DrawText("HOLE IN ONE!!!", 400,40,30,BLACK);
        DrawRectangleLinesEx(startbox, 3, BLACK);
        DrawRectangleRec(goal, BLACK);
        DrawRectangleLinesEx(goal, 3,RED);
        DrawText(TextFormat("initial %f & %f, final %f & %f", position.x,position.y, endpos.x,endpos.y),10,10,10,BLACK);
        DrawText(TextFormat("speed is %f & %f", speed.x, speed.y),20, 20, 10, BLACK );
        DrawText(TextFormat("score: %d", score), 30,40,20,RED);
    }
    if(current_screen==screen_game_3){
        if(last_level)last_level=0;
        //position = (Vector2){ 10, ground };
        float bgW = (icesky.width > 0) ? (float)icesky.width : (float)WIDTH;
            float bgH = (icesky.height > 0) ? (float)icesky.height : (float)HEIGHT;
            //DrawText(TextFormat("menu_bg: %d x %d, id=%d", menu_bg.width, menu_bg.height, menu_bg.id), 10, 700, 20, RED);
            Rectangle src={0.0,0.0,(float)bgW, (float)bgH};
            Rectangle dst={0.0,0.0,(float)WIDTH,(float)HEIGHT};
            Vector2 origin={0,0};
            DrawText("SCREEN 2 ACTIVE", 10, 100, 20, RED); 
            DrawTexturePro(icesky, src, dst, origin, 0.0, WHITE); 
        if(status){
            temp_screen=3; 
        speed=Vector2Add(speed, Vector2Scale(g, dt));
        position=Vector2Add(position, Vector2Scale(speed, dt));
         
        }
        if (position.y>ground){
            position.y=ground;
            speed_reduction(ptspdx, ptspdy, factor);
            
        }
        if(position.y<0){
            position.y=0;
            speed_reduction(ptspdx, ptspdy,factor);
        }
        /*if (position.y==startboxpos.y && (position.x>startboxpos.x && position.x<startboxpos.y+50)){
            position.y=HEIGHT;
            speed_reduction(ptspdx,ptspdy, factor);
            
        }*/
        if(fabs(speed.x)<5 ){
                speed.x=0;
            }
        if(fabs(speed.y)<20){
                speed.y=0;
            }
        if(position.x<0){
            position.x=0;
            speed.x=-speed.x;
        }
        else if(position.x> WIDTH-20){
            position.x=WIDTH-20;
            speed.x=-speed.x*factor;
        }
        /*if(IsKeyPressed(KEY_K)){
            speed.x=0;
            speed.y=0;
        }
        if(IsKeyDown(KEY_LEFT)){
            speed.x=-maxspeed;
        }
        if(IsKeyDown(KEY_RIGHT)){
            speed.x=maxspeed;
        }
        if(IsKeyDown(KEY_UP)){
            speed.y=-maxspeed;
        }
        if(IsKeyDown(KEY_DOWN)){
            speed.y=maxspeed;
        }*/
        Color grass = GetColor(0x5F9638FF);
        Color dirt  = GetColor(0x64351CFF);
        Color sand  = GetColor(0xDEB887FF);
        Color rock  = GetColor(0xB8CDE0FF);

        Rectangle obstacle1={500,ground-150, 30,150};
        Rectangle obstacle2={530,ground-150, 100,30};
        Rectangle obstacle3={1200,250, 200,40};
        Rectangle obstacle4={0,250, 1000,40};
        Rectangle obstacle5={1000-30,200,30,50};
        Rectangle obstacle6={1000-100,200-30, 100,30};
        Rectangle obstacle7={600,250-100,30,100};
        Rectangle obstacle8={600-70,250-130,100,30};
        Rectangle obstacle9={200,250-100,50,100};
        Rectangle obstacle10={600-100,250-40,100,40};
        Rectangle obstacle11={750,250-120,30,120};
        Rectangle obstacle12={750+30,250-120,60,30};
        Rectangle dest_f={560, 250-40-60, 30,60};
        Rectangle src_f={0,0, flag.width, flag.height};


        Vector2 t1a={1200,ground-100};
        Vector2 t1b={1200-100,ground};
        Vector2 t1c={1200,ground};

        Vector2 t2a={500,210};
        Vector2 t2b={500-40,250};
        Vector2 t2c={500,250};


        Rectangle ballrec = {position.x, position.y - 30, 30, 30};
        Rectangle startbox={10,ground, 50,10};
        Rectangle goal={550,250-40-1, 50,20};
        Rectangle star={300,70,30,30}; 
        Rectangle source={0,0,ball.width, ball.height};
        Rectangle dest={position.x,position.y-30,30,30};
        Rectangle groundrec={0,ground, WIDTH,HEIGHT-ground};
        Rectangle sand_1={800-20,ground-1, 100,20};
        Rectangle sand_2={200,150-1, 50,20};
        Rectangle sand_3={600-70,250-130-1, 100,10};
        Rectangle water_1={100,ground-1,200,40};
        Rectangle water_2={0,250-1,100,20};
        Rectangle water_3={1200,ground-1,200,40};
        
        
        DrawText(TextFormat("hit: %d ", hit), 10, 30,10,BLACK);
        DrawRectangleRec(groundrec, GetColor(0x014B43FF));
        
        //DrawText("congo!", 190,200, 50, LIGHTGRAY);
        DrawRectangleRec(startbox, BLUE);
        DrawRectangleRec(obstacle1, rock);
        DrawRectangleRec(obstacle2, rock);
        DrawRectangleRec(obstacle3, rock);
        DrawRectangleRec(obstacle4, rock);
        DrawRectangleRec(obstacle5, rock);
        DrawRectangleRec(obstacle6, rock);
        DrawRectangleRec(obstacle7, rock);
        DrawRectangleRec(obstacle8, rock);
        DrawRectangleRec(obstacle9, rock);
        DrawRectangleRec(obstacle10, rock);
        DrawRectangleRec(obstacle12, rock);
        DrawRectangleRec(obstacle11, rock);
        DrawRectangleRec(sand_1, GetColor(0xEAF4FBFF));
        DrawRectangleRec(sand_2, GetColor(0xEAF4FBFF));
        DrawRectangleRec(sand_3, GetColor(0xEAF4FBFF));
        DrawRectangleRec(water_1, GetColor(0x1E4E75FF));
        DrawRectangleRec(water_2, GetColor(0x1E4E75FF));
        DrawRectangleRec(water_3, GetColor(0x1E4E75FF));
        DrawRectangleLinesEx(obstacle1, 3,GetColor(0x4A6B8AFF));
        DrawRectangleLinesEx(obstacle2, 3,GetColor(0x4A6B8AFF));
        DrawRectangleLinesEx(obstacle3, 3,GetColor(0x4A6B8AFF));
        DrawRectangleLinesEx(obstacle4, 3,GetColor(0x4A6B8AFF));
        DrawRectangleLinesEx(obstacle5, 3,GetColor(0x4A6B8AFF));
        DrawRectangleLinesEx(obstacle6, 3,GetColor(0x4A6B8AFF));
        DrawRectangleLinesEx(obstacle7, 3,GetColor(0x4A6B8AFF));
        DrawRectangleLinesEx(obstacle8, 3,GetColor(0x4A6B8AFF));
        DrawRectangleLinesEx(obstacle9, 3,GetColor(0x4A6B8AFF));
        DrawRectangleLinesEx(obstacle10, 3,GetColor(0x4A6B8AFF));
        DrawRectangleLinesEx(obstacle11, 3,GetColor(0x4A6B8AFF));
        DrawRectangleLinesEx(obstacle12, 3,GetColor(0x4A6B8AFF));
        DrawTriangle(t1a,t1b,t1c, rock);
        DrawTriangle(t2a,t2b,t2c, rock);
        

        collcal(ballrec, startbox);
        collcal(ballrec, obstacle1);
        collcal(ballrec, obstacle2);
        collcal(ballrec, obstacle3);
        collcal(ballrec, obstacle4);
        collcal(ballrec, obstacle5);
        collcal(ballrec, obstacle6);
        collcal(ballrec, obstacle7);
        collcal(ballrec, obstacle8);
        collcal(ballrec, obstacle9);
        collcal(ballrec, obstacle10);
        collcal(ballrec, obstacle11);
        collcal(ballrec, obstacle12);
        snowcal(sand_1, ballrec);
        snowcal(sand_2, ballrec);
        snowcal(sand_3, ballrec);
        watercal(water_1,ballrec);
        watercal(water_2,ballrec);
        watercal(water_3,ballrec);

        trianglecal(ballrec, t1a,t1b,t1c);
        trianglecal(ballrec, t2a,t2b,t2c);

        if(speed.x==0 && speed.y==0){
            if(speed.x==0 && speed.y==0){
                    if(fresh_click){
                if(IsMouseButtonUp(MOUSE_BUTTON_LEFT)){
                    fresh_click = 0;
                    }
                }
                else{
                if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
        Vector2 mouse = GetMousePosition();
        Vector2 spd = Vector2Scale(Vector2Subtract(position, mouse), p_f);

        if(spd.x>maxspeed) spd.x=maxspeed;
        else if(spd.x<-maxspeed) spd.x=-maxspeed;
        if(spd.y>maxspeed) spd.y=maxspeed;
        else if(spd.y<-maxspeed) spd.y=-maxspeed;

        Vector2 prpos = position;
        prpos.x=prpos.x+15;;
        prpos.y-=15;
        float timegap = dt;       

            for(int i=0; i<100; i++){
                    spd = Vector2Add(spd, Vector2Scale(g, timegap));
                    prpos = Vector2Add(prpos, Vector2Scale(spd, timegap));
                    DrawCircle(prpos.x, prpos.y, 3, BLACK);
                }
            }          
        if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
            endpos=GetMousePosition();
            startpos = position;
            test_case++;
            

            speed_input= Vector2Subtract(startpos,endpos);
            speed_input=Vector2Scale(speed_input, p_f);
            if(CheckCollisionRecs(ballrec, sand_1)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            if(CheckCollisionRecs(ballrec, sand_2)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            if(CheckCollisionRecs(ballrec, sand_3)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            //speed_input=Vector2Scale(speed_input, 1.5);
            speed=Vector2Add(speed, speed_input);
            if(speed.x>maxspeed){
                speed.x=maxspeed;
            }
            else if(speed.x<-maxspeed){
                speed.x=-maxspeed;
            }
            if(speed.y>maxspeed){
                speed.y=maxspeed;
            }
            else if(speed.y<-maxspeed){
                speed.y=-maxspeed;
            }
            status++;
            hit++;
            hitpass++;
                }
            }
        }

    }
        if(star_point==0){
            //DrawRectangleRec(star, RED);
            //DrawText("star", star.x+3,star.y+3,7, WHITE);
        }
        if(CheckCollisionRecs(ballrec, star)){
            star_point=1;
        }
        trailpos[0].x=position.x+15;
        trailpos[0].y=position.y-15;

        float srms=sqrt(pow(speed.x,2)+ pow(speed.y,2));

        if(CheckCollisionRecs(ballrec, goal)){
            if(coll(ballrec, goal)==4 && srms<=700){
                score=130-(hit*15);
                hit=0;
                speed=Vector2Zero();
                gg++;
                position.x=10;
                position.y=ground;
                status=0;
                
            }
        }
        for(int i=0;i<30;i++){
            if ((trailpos[i].x != 0.0f) || (trailpos[i].y != 0.0f)){
                float ratio=(float) (30-i)/30;
                float trail_radius=8*ratio;
                DrawCircleV(trailpos[i],trail_radius, SKYBLUE );
            }
        }
        DrawTexturePro(flag, src_f,dest_f, origin, 0,WHITE);
        DrawTexturePro(ball, source, dest, origin, 0.0, WHITE);
        if(gg){
            PlaySound(winsound);
            totalScore+=score;
             isNewHighScore = (leaderboardCount == 0) || (totalScore > leaderboard[0].score);
            current_screen=screen_win;
             //AddScoreToLeaderboard(playerName, score); 
            unlock4=1;
            status=0;
            hit=0;
            test_case=-1;
            //score=0;
            star_point=0;
            gg=0;
        }
        
        if(hit>=10){
            PlaySound(losesound);
            totalScore+=score;
             //AddScoreToLeaderboard(playerName, score); 
           // musicOn = false;
            DrawText("you failed", 100,200,7,BLACK);
            current_screen=screen_lose;
            //score=0;
        }
        /*if(gg){
            DrawText("HOLE IN ONE!!!", 400,40,30,BLACK);
        }*/
        //if(speed.x==0 && speed.y==0){
        //}
        //DrawText("HOLE IN ONE!!!", 400,40,30,BLACK);
        DrawRectangleLinesEx(startbox, 3, BLACK);
        DrawRectangleRec(goal, BLACK);
        DrawRectangleLinesEx(goal, 3,RED);
        DrawText(TextFormat("initial %f & %f, final %f & %f", position.x,position.y, endpos.x,endpos.y),10,10,10,BLACK);
        DrawText(TextFormat("speed is %f & %f", speed.x, speed.y),20, 20, 10, BLACK );
        DrawText(TextFormat("score: %d", score), 30,40,20,RED);
    }
    
    if(current_screen==screen_game_5){
        //position = (Vector2){ 10, ground };
        last_level=1;
        float bgW = (lava_bg.width > 0) ? (float)lava_bg.width : (float)WIDTH;
            float bgH = (lava_bg.height > 0) ? (float)lava_bg.height : (float)HEIGHT;
            //DrawText(TextFormat("menu_bg: %d x %d, id=%d", menu_bg.width, menu_bg.height, menu_bg.id), 10, 700, 20, RED);
            Rectangle src={0.0,0.0,(float)bgW, -(float)bgH};
            Rectangle dst={0.0,0.0,(float)WIDTH,(float)HEIGHT};
            Vector2 origin={0,0};
            DrawText("SCREEN 2 ACTIVE", 10, 100, 20, RED); 
            DrawTexturePro(lava_bg, src, dst, origin, 0.0, WHITE); 
        if(status){
            temp_screen=5; 
        speed=Vector2Add(speed, Vector2Scale(g, dt));
        position=Vector2Add(position, Vector2Scale(speed, dt));
         
        }
        if (position.y>ground){
            position.y=ground;
            speed_reduction(ptspdx, ptspdy, factor);
            
        }
        if(position.y<0){
            position.y=0;
            speed_reduction(ptspdx, ptspdy,factor);
        }
        /*if (position.y==startboxpos.y && (position.x>startboxpos.x && position.x<startboxpos.y+50)){
            position.y=HEIGHT;
            speed_reduction(ptspdx,ptspdy, factor);
            
        }*/
        if(fabs(speed.x)<5 ){
                speed.x=0;
            }
        if(fabs(speed.y)<20){
                speed.y=0;
            }
        if(position.x<0){
            position.x=0;
            speed.x=-speed.x;
        }
        else if(position.x> WIDTH-20){
            position.x=WIDTH-20;
            speed.x=-speed.x*factor;
        }
        /*if(IsKeyPressed(KEY_K)){
            speed.x=0;
            speed.y=0;
        }
        if(IsKeyDown(KEY_LEFT)){
            speed.x=-maxspeed;
        }
        if(IsKeyDown(KEY_RIGHT)){
            speed.x=maxspeed;
        }
        if(IsKeyDown(KEY_UP)){
            speed.y=-maxspeed;
        }
        if(IsKeyDown(KEY_DOWN)){
            speed.y=maxspeed;
        }*/
        Color grass = GetColor(0x5F9638FF);
        Color dirt  = GetColor(0x64351CFF);
        Color sand  = GetColor(0xDEB887FF);
        Color rock  = GetColor(0x3A2A24FF);

        Rectangle obstacle1={200,ground-200,40,200};
        Rectangle obstacle2={200,ground-200-40, 500,40};
        Rectangle obstacle3={500,ground-200, 40,150};
        Rectangle obstacle4={700,200,240,40};
        Rectangle obstacle5={900,200-100,40,100};
        Rectangle obstacle6={1050,200,40,100};
        Rectangle obstacle7={1050,300,150,40};
        Rectangle obstacle8={900,ground-200-80,40,100};
        Rectangle obstacle9={900,ground-100-80,150,40};
        Rectangle obstacle10={940,ground-80,40,80};
        Rectangle obstacle11={200,200,150,40};
        Rectangle obstacle12={350,200-80,40,120};

        Vector2 t1a={700,200};
        Vector2 t1b={500,ground-200-40};
        Vector2 t1c={700,ground-200-40};

        Vector2 t2a={600,ground-100};
        Vector2 t2b={600,ground};
        Vector2 t2c={700,ground};


        Rectangle ballrec = {position.x, position.y - 30, 30, 30};
        Rectangle startbox={10,ground, 50,10};
        Rectangle goal={300,ground-1, 70,20};
        Rectangle star={300,70,30,30}; 
        Rectangle source={0,0,ball.width, ball.height};
        Rectangle dest={position.x,position.y-30,30,30};
        Rectangle groundrec={0,ground, WIDTH,HEIGHT-ground};
        Rectangle water_1={WIDTH-100,ground-1, 100,20};
        Rectangle water_2={60,ground-1, 140,20};
        //Rectangle sand_3={1280,ground-1, 100,30};
        Rectangle dest_f={300, ground-61, 30,60};
        Rectangle src_f={0,0, flag.width, flag.height};

        
        
        DrawText(TextFormat("hit: %d ", hit), 10, 30,10,BLACK);
        DrawRectangleRec(groundrec, GetColor(0x2B0B0BFF));
        
        //DrawText("congo!", 190,200, 50, LIGHTGRAY);
        DrawRectangleRec(startbox, BLUE);
        DrawRectangleRec(obstacle1, rock);
        DrawRectangleRec(obstacle2, rock);
        DrawRectangleRec(obstacle3, rock);
        DrawRectangleRec(obstacle4, rock);
        DrawRectangleRec(obstacle5, rock);
        DrawRectangleRec(obstacle6, rock);
        DrawRectangleRec(obstacle7, rock);
        DrawRectangleRec(obstacle8, rock);
        DrawRectangleRec(obstacle9, rock);
        DrawRectangleRec(obstacle10, rock);
        DrawRectangleRec(obstacle11, rock);
        DrawRectangleRec(obstacle12, rock);
        DrawRectangleRec(water_1, GetColor(0xFF4500FF));
        DrawRectangleRec(water_2, GetColor(0xFF4500FF));
        //DrawRectangleRec(sand_3, GetColor(0xDEB887FF));
        DrawRectangleLinesEx(obstacle1, 3,GetColor(0x332222FF));
        DrawRectangleLinesEx(obstacle2, 3,GetColor(0x332222FF));
        DrawRectangleLinesEx(obstacle3, 3,GetColor(0x332222FF));
        DrawRectangleLinesEx(obstacle4, 3,GetColor(0x332222FF));
        DrawRectangleLinesEx(obstacle5, 3,GetColor(0x332222FF));
        DrawRectangleLinesEx(obstacle6, 3,GetColor(0x332222FF));
        DrawRectangleLinesEx(obstacle7, 3,GetColor(0x332222FF));
        DrawRectangleLinesEx(obstacle8, 3,GetColor(0x332222FF));
        DrawRectangleLinesEx(obstacle9, 3,GetColor(0x332222FF));
        DrawRectangleLinesEx(obstacle10, 3,GetColor(0x332222FF));
        DrawRectangleLinesEx(obstacle11, 3,GetColor(0x332222FF));
        DrawRectangleLinesEx(obstacle12, 3,GetColor(0x332222FF));
        DrawTriangle(t1a,t1b,t1c, rock);
        DrawTriangle(t2a,t2b,t2c, rock);

        

        collcal(ballrec, startbox);
        collcal(ballrec, obstacle1);
        collcal(ballrec, obstacle2);
        collcal(ballrec, obstacle3);
        collcal(ballrec, obstacle4);
        collcal(ballrec, obstacle5);
        collcal(ballrec, obstacle6);
        collcal(ballrec, obstacle7);
        collcal(ballrec, obstacle8);
        collcal(ballrec, obstacle9);
        collcal(ballrec, obstacle10);
        collcal(ballrec, obstacle11);
        collcal(ballrec, obstacle12);
        //sandcal(sand_1,ballrec);
        //sandcal(sand_2, ballrec);
        //sandcal(sand_3, ballrec);
        watercal(water_1,ballrec);
        watercal(water_2,ballrec);

        trianglecal(ballrec, t1a,t1b,t1c);
        trianglecal(ballrec,t2a,t2b,t2c);

        if(speed.x==0 && speed.y==0){
            if(speed.x==0 && speed.y==0){
                    if(fresh_click){
                if(IsMouseButtonUp(MOUSE_BUTTON_LEFT)){
                    fresh_click = 0;
                    }
                }
                else{
                if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
        Vector2 mouse = GetMousePosition();
        Vector2 spd = Vector2Scale(Vector2Subtract(position, mouse), p_f);

        if(spd.x>maxspeed) spd.x=maxspeed;
        else if(spd.x<-maxspeed) spd.x=-maxspeed;
        if(spd.y>maxspeed) spd.y=maxspeed;
        else if(spd.y<-maxspeed) spd.y=-maxspeed;

        Vector2 prpos = position;
        prpos.x=prpos.x+15;;
        prpos.y-=15;
        float timegap = dt;       

            for(int i=0; i<100; i++){
                    spd = Vector2Add(spd, Vector2Scale(g, timegap));
                    prpos = Vector2Add(prpos, Vector2Scale(spd, timegap));
                    DrawCircle(prpos.x, prpos.y, 3, BLACK);
                }
            }          
        if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT)){
            endpos=GetMousePosition();
            startpos = position;
            test_case++;
            

            speed_input= Vector2Subtract(startpos,endpos);
            speed_input=Vector2Scale(speed_input, p_f);
            /*if(CheckCollisionRecs(ballrec, sand_1)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            if(CheckCollisionRecs(ballrec, sand_2)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            if(CheckCollisionRecs(ballrec, sand_3)){
                speed_input=Vector2Scale(speed_input, sand_p_f);
            }
            //speed_input=Vector2Scale(speed_input, 1.5);*/
            speed=Vector2Add(speed, speed_input);
            if(speed.x>maxspeed){
                speed.x=maxspeed;
            }
            else if(speed.x<-maxspeed){
                speed.x=-maxspeed;
            }
            if(speed.y>maxspeed){
                speed.y=maxspeed;
            }
            else if(speed.y<-maxspeed){
                speed.y=-maxspeed;
            }
            status++;
            hit++;
            hitpass++;
                }
            }
        }

    }
        if(star_point==0){
            //DrawRectangleRec(star, RED);
            //DrawText("star", star.x+3,star.y+3,7, WHITE);
        }
        if(CheckCollisionRecs(ballrec, star)){
            star_point=1;
        }
        trailpos[0].x=position.x+15;
        trailpos[0].y=position.y-15;

        float srms=sqrt(pow(speed.x,2)+ pow(speed.y,2));

        if(CheckCollisionRecs(ballrec, goal)){
            if(coll(ballrec, goal)==4 && srms<=700){
                score=200-(hit*20);
                hit=0;
                speed=Vector2Zero();
                position.x=10;
                position.y=ground;
                status=0;
                gg++;
                
            }
        }
        for(int i=0;i<30;i++){
            if ((trailpos[i].x != 0.0f) || (trailpos[i].y != 0.0f)){
                float ratio=(float) (30-i)/30;
                float trail_radius=8*ratio;
                DrawCircleV(trailpos[i],trail_radius, SKYBLUE );
            }
        }
        
        DrawTexturePro(flag, src_f,dest_f, origin, 0,WHITE);
        DrawTexturePro(ball, source, dest, origin, 0.0, WHITE);
        if(gg){
            PlaySound(winsound);
            totalScore+=score;
             isNewHighScore = (leaderboardCount == 0) || (totalScore > leaderboard[0].score);
            current_screen=screen_win;
            // AddScoreToLeaderboard(playerName, score);  
            status=0;
            hit=0;
            test_case=-1;
            //score=0;
            star_point=0;
            gg=0;
        }
        

        
        
        
        
        if(hit>=15){
            PlaySound(losesound);
            totalScore+=score; 
            //AddScoreToLeaderboard(playerName, score);   
           // musicOn = false;
            DrawText("you failed", 100,200,7,BLACK);
            current_screen=screen_lose;
            //score=0;
        }
        /*if(score){
            DrawText("HOLE IN ONE!!!", 400,40,30,BLACK);
        }*/
        //if(speed.x==0 && speed.y==0){
        //}
        //DrawText("HOLE IN ONE!!!", 400,40,30,BLACK);
        DrawRectangleLinesEx(startbox, 3, BLACK);
        DrawRectangleRec(goal, BLACK);
        DrawRectangleLinesEx(goal, 3,RED);
        DrawText(TextFormat("initial %f & %f, final %f & %f", position.x,position.y, endpos.x,endpos.y),10,10,10,BLACK);
        DrawText(TextFormat("speed is %f & %f", speed.x, speed.y),20, 20, 10, BLACK );
        DrawText(TextFormat("score: %d", score), 30,40,20,RED);
    }
        EndDrawing();
}
    CloseWindow();
    CloseAudioDevice();
    return 0;   
}

#define _CRT_SECURE_NO_WARNINGS
#include "fileio.h"
#include "model.h"
#include "error.h"
#include "ui.h"
#include "util.h"
#include "auth.h"
#include "news.h"
#include "comment.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <windows.h>
#include <limits.h>

#define NORMAL_LIST 0
#define STATUE_LIST 1
#define MAX_SEARCH_RESULTS 200
#define MAX_SORT_RESULTS 200
#define MAX_STATICS_RESULTS 200
#define MAIN_SEARCH   10
#define ADM_SEARCH    11
#define PERSON_SEARCH 12

UserNode* findUserById(UserNode* head, int id);//写完user.c移动进去
static void clearScreen(void);//清理屏幕
static void pressToContinue(void);//按键以继续
static void waitTwoSeconds(void);//等两秒
static void dividing_line(void);//分割线
static int requireLogin(UserNode* currentUser);//需要用户权限
static int requireAdmin(UserNode* currentUser);//需要管理员权限
static int readInput(char* buf, int size);//处理所有输入时非用户输入问题
static int loginMenu(UserNode** userHead, UserNode** currentUser);
static int registerMenu(UserNode** userHead, UserNode** currentUser);
static int newsMenu(UserNode** userHead,NewsNode** newsHead, CommentNode** commentHead,UserNode** currentUser,int newsId);
static int commentMenu(NewsNode** newsHead,CommentNode** commentHead,UserNode** currentUser,int newsId);
static int filterMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int mymenuMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int newsPublishMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int newsManagementMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int statisticsMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,UserNode** currentUser);
static int administratorNewsManagementMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int reviewMenu(UserNode** userHead,NewsNode** newsHead,NewsNode** deletedHead,CommentNode** commentHead,UserNode** currentUser);
static int userManagementMenu(UserNode** userHead,UserNode** currentUser);
static int settingMenu(UserNode** userHead);
static void showStartupScreen(void);
static void showExitScreen(void);
static int reviewUi(NewsNode** newsHead, UserNode** currentUser, NewsNode* target);
static int changeUi(NewsNode** newsHead,UserNode** currentUser, NewsNode** deletedHead,NewsNode* target);
static int showComment(UserNode* userHead, CommentNode* commentHead, int newsId);
static int inputTitle(char* command, int cmdSize, char* title);
static int inputName(char* command, int cmdSize, char* name);
static int inputCategory(char* command, int cmdSize, Category* category);
static int inputContent(char* command, int cmdSize, char* content);
static int pageMaxOf(int total, int pageSize);
static int turnPage(PageState* state, int total, int delta);
static int cmpNews(const void* pa, const void* pb);
static int browseNewsList(NewsNode* list[],int count,PageState* page,NewsNode** selected, int showStatus);
static void printNewsForBrowse(int pageStart, int pageEnd, NewsNode* list[], int showStatus);
static void printNewsRow(NewsNode* n, int serial);
static void showPersonalNews(NewsNode* p,UserNode* userHead,CommentNode* commentHead);
static void showDeletedNewsDetail(NewsNode* p, UserNode* userHead, CommentNode* commentHead);
static int searchResultWord(UserNode* userHead,const char* title, const char* content, const char* name,const char* time,Category category,NewsNode* results[],NewsNode* back[],int count);
static int searchManu(NewsNode** newsHead,UserNode** currentUser,NewsNode** deletedHead,UserNode** userHead,CommentNode** commentHead,NewsNode* list[],int count,int kind);
static void staticPersonalResult(const char* start, const char* end, NewsNode* list[], int count);
static int isWithinTimeRange(const char* start, const char* end, NewsNode* judge);
static void staticADMResult(const char* start, const char* end, NewsNode* list[], UserNode* userHead, int count);
static int searchResult(UserNode* userHead,
    const char* title,
    const char* content,
    const char* name,
    const char* timeStart,
    const char* timeEnd,
    Category category,
    NewsNode* results[],
    NewsNode* back[],
    int count);

//启动ui程序，进入主界面
int uiRun(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead) {
    showStartupScreen();//启动画面
    int running = 1;//循环开关
    char command[32];//用户输入的指令
    PageState mainPage = { 1, 10 };;//页数从0开始
    UserNode* currentUser = NULL;   /* NULL 表示访客 */
    while (running) {//主界面
        clearScreen();
        int count = 0;
        NewsNode* p = *newsHead;
        NewsNode* list[MAX_SEARCH_RESULTS];//录入列表
        while (p != NULL) {
            if (p->status == NewsStatus_PASS)
                list[count++] = p;
            p = p->next;
        }
        printf("--------------Main Menu-------------\n\n");
        int pageStart = (mainPage.page - 1) * mainPage.pageSize;//每页起始总列表id
        int pageEnd = pageStart + mainPage.pageSize;//每页结束总列表id
        if (pageEnd > count) pageEnd = count;

        printNewsForBrowse(pageStart, pageEnd, list, NORMAL_LIST);//打印本页面
        //当前页面
        printf("\n                             %d / %d\n",mainPage.page, pageMaxOf(count, mainPage.pageSize));
        dividing_line();

        printf("You can:\n1，输入“quit”退出系统。\n"
        );
        if (count != 0) {
            printf("2，输入“news_x”（阿拉伯数字）进入第x个新闻。\n"
                "3，输入“filter”进入排序。\n"
                "4，输入“search”进入搜索。\n"
                "5，输入“u/d”切换至新闻列表的上一页/下一页。\n");
        }

        dividing_line();

        if (currentUser == NULL) {//登录状态
            printf("                          您是：访客\n");
            printf("  请输入“login”登录。\n");
            printf("提示：未登录将只能进行翻页和查看新闻操作，无法进行检索，搜索，进入个人菜单，发表评论等操作。\n");
            dividing_line();
            printf("\n");
        } else {
            printf("      当前用户：%s | 身份：%s\n",currentUser->name, currentUser->role == ROLE_ADMIN ? "管理员" : "普通用户");
            printf("  请输入“mymenu”进入个人菜单。\n");
            dividing_line();
            printf("\n");
        }
        
        printf("请输入：");

        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;//读取用户输入出错
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            showExitScreen();//退出画面
            running = 0;

            //登录
        } else if (strcmp(command, "login") == 0) {
            if (currentUser != NULL) {
                printf("已登录。\n");
                pressToContinue();
            } else {
                int result = loginMenu(userHead, &currentUser); //调用登录界面
                if (result != ERR_OK) {
                    printf("打开登录界面失败，错误码：%d\n", result);
                    pressToContinue();
                }
            }

            //检索
        } else if (strcmp(command, "filter") == 0) {
            if (count == 0) {
                printf("指令无效，无新闻可排序。\n");
                pressToContinue();
            }else{
                if (currentUser == NULL) {//检查是否登录
                    printf("请先登录。\n");
                    pressToContinue();
                    int result = loginMenu(userHead, &currentUser);//调用登录界面
                    if (result != ERR_OK) {
                        printf("打开登录界面失败，错误码：%d\n", result);
                        pressToContinue();
                    }
                } else {
                    int result = filterMenu(userHead, newsHead, deletedHead, commentHead, &currentUser);//调用检索界面
                    if (result != ERR_OK) {
                        printf("打开排序界面失败，错误码：%d\n", result);
                        pressToContinue();
                    }
                }
            }

            //搜索
        } else if (strcmp(command, "search") == 0) {
            if (count == 0) {
                printf("指令无效，无新闻可检索。\n");
                pressToContinue();
            } else {
                if (currentUser == NULL) {//检查是否登录
                    printf("请先登录。\n");
                    pressToContinue();
                    int result = loginMenu(userHead, &currentUser);//调用登录
                    if (result != ERR_OK) {
                        printf("打开登录界面失败，错误码：%d\n", result);
                        pressToContinue();
                    }
                } else {
                    int result = searchManu(newsHead, &currentUser, deletedHead, userHead, commentHead,list, count, MAIN_SEARCH); //调用搜索界面
                    if (result != ERR_OK && result != ERR_OK_QUIT) {
                        printf("打开搜索界面失败，错误码：%d\n", result);
                        pressToContinue();
                    }
                }
            }

            //上一页
        } else if (strcmp(command, "u") == 0) {
            turnPage(&mainPage, count, -1);
            //下一页
        } else if (strcmp(command, "d") == 0) {
            turnPage(&mainPage, count, +1);
            //个人界面
        } else if (strcmp(command, "mymenu") == 0) {
            if (currentUser == NULL) {
                printf("请先登录。\n");
                pressToContinue();
                int result = loginMenu(userHead, &currentUser);
                if (result != ERR_OK) {
                    printf("打开登录界面失败，错误码：%d\n", result);
                    pressToContinue();
                }
            } else {
                int result = mymenuMenu(userHead, newsHead, deletedHead, commentHead, &currentUser);//调用个人界面
                if (result != ERR_OK) {
                    printf("打开个人界面失败，错误码：%d\n", result);
                    pressToContinue();
                }
            }

            //新闻界面
        } else if (strncmp(command, "news_", 5) == 0) {
            if (count == 0) {
                printf("指令无效，无新闻可打开。\n");
                pressToContinue();
            } else {
                int index = 0;
                int parseResult = parseIndex(command, &index);//检验指令
                if (parseResult == ERR_OK &&
                    index >= 1 &&
                    pageStart + index <= count) {

                    NewsNode*selected = list[pageStart + index - 1];
                    int result = newsMenu(userHead, newsHead, commentHead, &currentUser, selected->id);//按编号打开，调用新闻详情
                    if (result != ERR_OK) {
                        printf("打开新闻失败，错误码：%d\n", result);
                        pressToContinue();
                    }
                } else {
                    printf("输入格式错误。");
                    pressToContinue();
                    continue;
                }
            }
        } 
        ///////////////////////////////////////////////////////////////////////
        else if (strcmp(command, "123123") == 0) {//后门，记得做完后删
            UserNode* p = *userHead;
            while (p->role != ROLE_ADMIN) {
                p = p->next;
            }
            currentUser = p;
            ////////////////////////////////////////////////////////////////

        }else {
                printf("输入无效，请重新输入。");//用户无效命令
                pressToContinue();
        }
    }
    return ERR_OK;
}



//登录界面
static int loginMenu(UserNode** userHead,
    UserNode** currentUser) {
    int running = 1;
    char email[EMAIL_LEN];
    char password[PASSWORD_LEN];
    while (running) {
        clearScreen();
        printf("--------------Login Menu-------------\n\n");
        printf("#你好，会员！ 或者…………成为会员？#\n\n");
        printf("请输入您的邮箱。\n    （或者您想要注册？请输入“register”!）\n输入“quit”以返回菜单\n");
        dividing_line();
        printf("请输入：");
        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
        return ERR_OK;
        } else if (strcmp(command, "register") == 0) {

            //调用注册界面
            int result = registerMenu(userHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打开注册界面失败，错误码：%d\n", result);
                pressToContinue();
            } else {
                return ERR_OK;
            }
        } else {       
            strcpy(email, command);
            int result = isValidEmail(email);//邮箱检验
            if (result == ERR_INVALID_INPUT) {
                printf("\n输入邮件格式有误。\n");
                pressToContinue();
            } else {
                printf("\n请输入密码：");
                if (readInput(password, sizeof(password)) != ERR_OK) return ERR_INPUT;//读取用户输入出错
                int result = isValidPassword(password);//检验密码
                if (result != ERR_OK) {
                    printf("\n输入错误，错误码：%d\n", result);
                    pressToContinue();
                } else {

                    //调用登录
                    int result = authLogin(*userHead, currentUser, email, password);
                    if (result == ERR_OK) {
                        UserNode* user = *currentUser;
                        printf("\n登录成功！欢迎欢迎，热烈欢迎！！！\n");
                        if (user->role == ROLE_ADMIN) {
                            printf("身份：管理员。\n");
                        } else {
                            printf("身份：普通用户。\n");
                        }
                        pressToContinue();
                        return ERR_OK;
                    } else if (result == ERR_WRONG_PASSWORD || result == ERR_NOT_FOUND) {
                        printf("\n邮箱或密码错误，请重新输入。\n");
                        pressToContinue();
                    } else {
                        printf("\n登录失败，错误码：%d\n", result);
                        pressToContinue();
                    }
                }
            }
        }
        
    }
    return ERR_OK;
}

//注册界面
static int registerMenu(UserNode** userHead,UserNode** currentUser) {
    clearScreen();
    printf("------------Register Menu-----------\n\n");
    int runningOut = 1;
    char email[EMAIL_LEN];
    char name[NAME_LEN];
    char password[PASSWORD_LEN];
    char confirm[PASSWORD_LEN];
    while (runningOut) {
        printf("欢迎注册！请依次输入您的：邮箱、用户名、密码。\n     输入“quit”以退出。\n\n");
        dividing_line();
        printf("您的邮箱是：");
        int running = 1;
        while (running) {//循环输入邮箱
            if (readInput(email, sizeof(email)) != ERR_OK) return ERR_INPUT;//读取用户输入出错
            if (strcmp(email, "quit") == 0 || strcmp(email, "q") == 0) {//用户退出指令
                printf("\n退出");
                waitTwoSeconds();
                return ERR_OK;
            }
            if (isValidEmail(email) != ERR_OK) {//验证邮箱格式
                printf("\n邮件格式有误。\n请再次输入邮箱：");
                continue;
            } else {
                running = 0;
            }
        }
        printf("\n请输入名称：");
        running = 1;
        while (running) {//循环输入名字
            if (readInput(name, sizeof(name)) != ERR_OK) return ERR_INPUT;
            if (strcmp(name, "quit") == 0 || strcmp(name, "q") == 0) {//用户退出指令
                printf("\n退出");
                waitTwoSeconds();
                return ERR_OK;
            }
            if (isValidName(name) != ERR_OK) {//验证名称
                printf("\n名称格式有误。\n请再次输入名称：");
                continue;
            } else {
                running = 0;
            }
        }
        printf("\n请输入密码：");
        running = 1;
        while (running) {//循环输入密码
            if (readInput(password, sizeof(password)) != ERR_OK) return ERR_INPUT;
            if (strcmp(password, "quit") == 0 || strcmp(password, "q") == 0) {//用户退出指令
                printf("\n退出");
                waitTwoSeconds();
                return ERR_OK;
            }
            if (isValidPassword(password) != ERR_OK) {//验证密码
                printf("\n密码格式有误。\n请再次输入密码：");
                continue;
            }else {
                clearScreen();
                printf("\n请再次输入密码以确认：");
                if (readInput(confirm, sizeof(confirm)) != ERR_OK) return ERR_INPUT;//二次验证
                if (isValidPassword(confirm) != ERR_OK) {
                    printf("\n密码格式有误。\n请再次输入密码：");
                    continue;
                } else {
                    if (strcmp(password, confirm) == 0) {

                        //调用注册
                        int result = authRegister(userHead, currentUser, email, name, password);
                        if (result != ERR_OK) {
                            printf("\n注册失败，错误码：%d\n", result);
                            pressToContinue();
                            running = 0;
                        } else {
                            printf("\n恭喜，注册成功!");
                            pressToContinue();
                            return ERR_OK;
                        }
                    } else {
                        printf("\n两次输入密码不符，请重新输入:");
                    }
                }
            }
        }
    }
    return ERR_OK;
}



//新闻界面
static int newsMenu(UserNode** userHead,
    NewsNode** newsHead,
    CommentNode** commentHead,
    UserNode** currentUser,
    int newsId){//打开的新闻在全部新闻中通过审核的编码
        
    int running = 1;

    while(running){
        clearScreen();
         printf("--------------News Menu-------------\n\n");
         NewsNode* p = findNewsById(*newsHead, newsId);
         if (p == NULL)return ERR_NOT_FOUND;

         printf("%s\n\n",p->title);//打印标题
         dividing_line();
         printf("\n%s\n\n", p->content);//打印内容
         dividing_line();
         UserNode* g = findUserById(* userHead, p->authorId);
         printf("分类：%s\n", categoryText(p->category));
         printf("%s\n", g->name);//打印作者
         printf("%s\n", p->publishTime);//打印时间

        dividing_line();
        int result = showComment(*userHead, *commentHead, newsId);//调用打印评论
        if (result != ERR_OK)return result;
        dividing_line();

        printf("1，输入“quit”退出。\n2，输入“comment”发表评论。\n\n");
        printf("请输入：");

        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
        return ERR_OK;

        }else if(strcmp(command, "comment" ) == 0 && *currentUser != NULL){
            int result =  commentMenu(newsHead, commentHead,currentUser,p->id);//调用评论界面
            if (result != ERR_OK) {
                printf("打开发布评论界面失败，错误码：%d\n", result);
                pressToContinue();
            }
        }else{
            printf("未登录或指令错误。\n");
            pressToContinue();
        }
    }
    return ERR_OK;
}

//打印评论内容
static int showComment(UserNode* userHead, 
    CommentNode* commentHead, 
    int newsId) {

    CommentNode* p = commentHead;
    int number = 1;
    while (p != NULL) {
        if (p->newsId == newsId) {//评论列表找对应该新闻
            UserNode* g = userHead;
            int statue = 0;
            while (g != NULL) {
                if (p->userId == g->id) {//按该评论绑定id查用户
                    statue++;
                    break;
                }
                g = g->next;
            }
            if (statue != 0) { 
                printf("%d |名称：%s | %s |评论时间：%s\n", number, g->name, p->content, p->time); 
            } else {
                printf("%d |名称：未找到| %s |评论时间：%s\n", number, p->content, p->time);
            }
            number++;
        }
        p = p->next;
    }
    if (number == 1)printf("暂无评论。\n");
    return ERR_OK;
}

//发布评论界面
static int commentMenu(
    NewsNode** newsHead,
    CommentNode** commentHead,
    UserNode** currentUser,
    int newsId) {//这个是总id
        
    int running = 1;

    while(running){
        clearScreen();
        printf("------------Comment Menu------------\n");
        printf("请输入您的评论。\n输入“quit”以退出。\n");
        dividing_line();
        printf("请输入：");

        char comment[COMMENT_LEN];
        if (readInput(comment, sizeof(comment)) != ERR_OK) return ERR_INPUT;
        comment[strcspn(comment, "\r\n")] = '\0';
        if (strcmp(comment, "quit") == 0 || strcmp(comment, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        }else{
            int result = isValidComment(comment);//检验评论格式
            if (result != ERR_OK) {
                printf("\n输入格式错误，请重新输入。\n");
                continue;
            }
            result = addComment(commentHead,* newsHead,* currentUser,newsId,comment);//调用添加评论
            if (result != ERR_OK) {
                return result;
            }
            printf("评论发布成功！\n");
            pressToContinue();
            return ERR_OK;
        }
    }
    return ERR_OK;
}

static int sortField = 0;    /* 0 时间，1 名称，2 评论数 */
static int sortOrder = 1;    /* 1 升序，-1 降序 */
static UserNode* sortUserHead = NULL;

//排序界面
static int filterMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead,
    UserNode** currentUser) {
    
    PageState filterPage = { 1,10 };
    int running = 1;

    while (running) {
        clearScreen();
        printf("-------------Filter Menu-------------\n\n");
        printf("you can：\n1,输入“quit”返回主菜单。\n"
            "2,输入“time”按时间排序。\n"
            "3,输入“title”按新闻名称排序。\n"
            "4,输入“name”按作者名称排序。\n"
            "5,输入“comment”按评论数排序。\n\n");
        dividing_line();
        printf("请输入：");
        char command[32];//用户输入的指令
        char order[32];
        NewsNode* list[MAX_SORT_RESULTS];//定义指针数组
        int count = 0;//导入多少地址
        for (NewsNode* p = *newsHead; p != NULL;p = p->next) {//填装地址数组
            if (p->status == NewsStatus_PASS) {
                list[count++] = p;
            }
        }
           
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else if (strcmp(command, "time") == 0) {
            sortField = 0;

        } else if (strcmp(command, "title") == 0) {
            sortField = 1;

        } else if (strcmp(command, "name") == 0) {
            sortField = 2;

        } else if (strcmp(command, "comment") == 0) {
            sortField = 3;

        }else {
            printf("输入错误，请重新输入。");
            pressToContinue();
            continue;
        }
        printf("输入“asc”选择升序，输入“desc”选择降序。\n请输入：");
        if (readInput(order, sizeof(order)) != ERR_OK) return ERR_INPUT;
        order[strcspn(order, "\r\n")] = '\0';

        if (strcmp(order, "quit") == 0 || strcmp(order, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else if (strcmp(order, "asc") == 0) {
            sortOrder = 1;

        } else if (strcmp(order, "desc") == 0) {
            sortOrder = -1;
        } else {
            printf("输入错误，请重新输入。");
            pressToContinue();
            continue;
        }
        sortUserHead = *userHead;
        qsort(list, count, sizeof(list[0]), cmpNews);//调用快排，填数组
        filterPage.page = 1;

        int browsing = 1;
        while (browsing) {
            NewsNode* selected = NULL;

            int result = browseNewsList(list, count, &filterPage,//调用通用浏览器
                &selected, NORMAL_LIST);

            if (result == ERR_OK_QUIT) {
                browsing = 0;
            } else if (result != ERR_OK) {
                printf("排序结果列表出错，错误码：%d\n", result);
                pressToContinue();
                browsing = 0;
            } else if (selected != NULL) {
                int openResult = newsMenu(userHead, newsHead, commentHead,//调用新闻详情
                    currentUser, selected->id);
                if (openResult != ERR_OK) {
                    printf("打开新闻失败，错误码：%d\n", openResult);
                    pressToContinue();
                }
            }
        }

    }
    return ERR_OK;
}


//排序方法
static int cmpNews(const void* pa, const void* pb) {
    const NewsNode* a = *(const NewsNode* const*)pa;
    const NewsNode* b = *(const NewsNode* const*)pb;


    int c;
    if (sortField == 0) {
        c = strcmp(a->publishTime, b->publishTime);
    } else if (sortField == 1) {
        c = strcmp(a->title, b->title);
    } else if (sortField == 2) {
        UserNode* ua = findUserById(sortUserHead, a->authorId);
        UserNode* ub = findUserById(sortUserHead, b->authorId);
        const char* na = ua ? ua->name : "";
        const char* nb = ub ? ub->name : "";
        c = strcmp(na, nb);
    } else {
        c = (a->commentCount > b->commentCount)
            - (a->commentCount < b->commentCount);
    }

    c *= sortOrder;
    if (c != 0) return c;

    /* 字段相等时按 id 升序，避免顺序不稳定 */
    return (a->id > b->id) - (a->id < b->id);
}



//个人界面
static int mymenuMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead,
    UserNode** currentUser) {
    UserNode* user = *currentUser;

    if (user == NULL) {
        clearScreen();
        printf("请先登录。\n");
        pressToContinue();
        return ERR_NOT_LOGGED_IN;
    }
    int running = 1;
    while (running) {
        clearScreen();
        printf("---------------My Menu--------------\n\n");
        printf("向您问好！ %s。\n\n身份：%s \n", user->name, user->role == ROLE_ADMIN ? "管理员" : "普通用户");
        dividing_line();
        printf("1，输入“quit”返回主菜单。\n"
            "2，输入“publish”进入新闻发布。\n"
            "3，输入“manage”进入个人新闻管理。\n"
            "4，输入“stat”进入新闻统计。\n"
            "5，输入“login”进入登录界面以切换账号。\n");
        if (user->role == ROLE_ADMIN) {//管理员状态
            printf("6，输入“adm_m”进入管理员新闻管理。\n"
                "7，输入“review”进入审核。\n"
                "8，输入“user”进入用户管理。\n");
        }
        dividing_line();
        printf("请输入：");
        char command[EMAIL_LEN];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            running = 0;
        } else if (strcmp(command, "publish") == 0) {
            //调用新闻发布界面
            int result = newsPublishMenu(userHead,newsHead,deletedHead,commentHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打开新闻发布界面失败，错误码：%d\n", result);
                pressToContinue();
            }
        } else if (strcmp(command, "manage") == 0) {
            //调用个人新闻管理界面
            int result = newsManagementMenu(userHead,newsHead,deletedHead,commentHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打个人新闻管理界面失败，错误码：%d\n", result);
                pressToContinue();
            }
        } else if (strcmp(command, "stat") == 0) {
            //调用统计界面
            int result = statisticsMenu(userHead, newsHead, deletedHead, currentUser);
            if (result != ERR_OK) {
                printf("\n打开统计界面失败，错误码：%d\n", result);
                pressToContinue();
            }
        } else if (strcmp(command, "login") == 0) {
            //调用登录
            int result = loginMenu(userHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打开登录界面失败，错误码：%d\n", result);
                pressToContinue();
            }
        } else if (strcmp(command, "adm_m") == 0&&user->role == ROLE_ADMIN) {
            //调用管理员新闻管理界面
            int result =administratorNewsManagementMenu(userHead, newsHead, deletedHead, commentHead, currentUser);
            if (result != ERR_OK) {
                printf("\n打开管理员新闻管理界面失败，错误码：%d\n", result);
                pressToContinue();
            }
        } else if (strcmp(command, "review") == 0 &&user->role == ROLE_ADMIN) {
            //调用审核界面
            int result =  reviewMenu(userHead, newsHead, deletedHead,commentHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打审核界面失败，错误码：%d\n", result);
                pressToContinue();
            }
        } else if (strcmp(command, "user") == 0 &&user->role == ROLE_ADMIN) {
            //调用用户管理界面
            int result = userManagementMenu(userHead,currentUser);
            if (result != ERR_OK) {
                printf("\n打用户管理界面失败，错误码：%d\n", result);
                pressToContinue();
            }
        } else {
            printf("指令错误或无权限。\n");
            pressToContinue();
        }
    }
    return ERR_OK;
}

//新闻发布入口
static int newsPublishMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead,
    UserNode** currentUser) {
        
    char command[CONTENT_LEN];
    int i = 1;
    char title[TITLE_LEN];
    char content[CONTENT_LEN];
    Category category;
    int running = 1;
    
    while (running) {
        clearScreen();
        printf("------------Publish Menu------------\n\n");
        printf("请依次输入标题，正文，最后选择类型。\n\n输入“quit”以退出。\n");
        dividing_line();
        running = 1;//循环输入标题
        while (running) {
            int result = inputTitle(command, sizeof command, title);//调用循环输入标题
            switch (result) {
            case ERR_OK_QUIT:
                return ERR_OK;break;
            case ERR_OK:
                running = 0;
            default:
                break; // ERR_INPUT 等：保持 running=1，重新输入
            }
        }
        running = 1;//循环输入正文
        while (running) {
            int result = inputContent(command, sizeof command, content);//调用循环输入标题
            switch (result) {
            case ERR_OK_QUIT:
                return ERR_OK;break;
            case ERR_OK:
                running = 0;
            default:
                break; // ERR_INPUT 等：保持 running=1，重新输入
            }
        }
        running = 1;//循环输入类型
        while (running) {
            int result = inputCategory(command, sizeof command, &category);//调用循环输入标题
            switch (result) {
            case ERR_OK_QUIT:
                return ERR_OK;break;
            case ERR_OK:
                running = 0;
            default:
                break; // ERR_INPUT 等：保持 running=1，重新输入
            }
        }

        int result = publishNews(*currentUser, newsHead, *deletedHead,//调用发布新闻
            title, content, category);
        if (result != ERR_OK) {
            printf("提交新闻失败，错误码：%d\n", result);
            pressToContinue();
        } else {
            printf("已提交审核！");
            pressToContinue();
            return ERR_OK;
        }
    }
    return ERR_OK;
}

//个人新闻管理入口
static int newsManagementMenu(UserNode * *userHead,
    NewsNode * *newsHead,
    NewsNode * *deletedHead,
    CommentNode * *commentHead,
    UserNode * *currentUser) {
    
    PageState managePage = { 1, 10 };
    int running = 1;
    UserNode* user = *currentUser;
    while (running) {
        NewsNode* list[MAX_SEARCH_RESULTS];//地址数组
        NewsNode* p = *newsHead;
        int count = 0;
        while (p != NULL) {
            if(p->authorId == user->id)list[count++] = p;
            p = p->next;
        }
        clearScreen();
        printf("---------News Management Menu-------\n");

        printf("youcan：\n1，输入“view”进入浏览列表。\n2，输入“search”进入搜索。\n");
        dividing_line();
        printf("请输入：");
        char command[32];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else if (strcmp(command, "view") == 0) {//查看列表
            int browsing = 1;
            while (browsing) {
                managePage.page = 1;
                NewsNode* selected = NULL;

                int result = browseNewsList(list, count, &managePage,//调用通用浏览器
                    &selected, STATUE_LIST);

                if (result == ERR_OK_QUIT) {
                    browsing = 0;
                } else if (result != ERR_OK) {
                    printf("浏览器出错，错误码：%d\n", result);
                    pressToContinue();
                    browsing = 0;
                } else if (selected != NULL) {
                    showPersonalNews(selected, *userHead, *commentHead);
                }
            }
        } else if (strcmp(command, "search") == 0) {//搜索界面
            int result = searchManu(newsHead, currentUser, deletedHead,
                userHead, commentHead, list, count, PERSON_SEARCH);
            if (result == ERR_OK_QUIT) {
                continue;
            } else if (result == ERR_OK) {
                return ERR_OK;
            } else {
                printf("搜索错误，错误码：%d", result);
                continue;
            }
        } else {
            printf("输入格式错误，请重新输入。\n");
            pressToContinue();
        }
    }
    return ERR_OK;
}

//显示个人新闻（只读）
static void showPersonalNews(NewsNode* p,
    UserNode* userHead,
    CommentNode* commentHead) {
    clearScreen();
    printf("标题：%s\n", p->title);
    dividing_line();
    printf("正文：%s\n", p->content);
    dividing_line();
    printf("分类：%s\n", categoryText(p->category));
    printf("状态：%s\n", statusText(p->status));
    printf("提交时间：%s\n", p->submitTime);

    if (p->publishTime[0] != '\0')
        printf("原发布时间：%s\n", p->publishTime);
    printf("评论数：%d\n", p->commentCount);

    dividing_line();
    pressToContinue();
}

//统计入口
static int statisticsMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    UserNode** currentUser) {
        
    int running = 1;

    while(running){
        UserNode* user = *currentUser;
        NewsNode* list[MAX_STATICS_RESULTS];
        NewsNode* p = *newsHead;
        int count = 0;
        
        if (user->role == ROLE_USER) {
            while (p != NULL) {
                if (p->authorId == user->id){
                    list[count++] = p;
                    }
                p = p->next;
            }
        } else {
            while (p != NULL) {
                list[count++] = p;
                p = p->next;
            }
        }
    	UserNode* g = *userHead;
		while (g != NULL) {
			g = g->next;
		}
        clearScreen();
        printf("-----------Statistics Menu----------\n\n");
        printf("请依次输入起止时间。\n格式：xxxx（年）-xx（月）-xx（日）\n输入“quit”退出。\n");
        dividing_line();
        printf("请输入开始时间：");
        char startTime[TIME_LEN];//用户输入的指令
        if (readInput(startTime, sizeof(startTime)) != ERR_OK) return ERR_INPUT;
        startTime[strcspn(startTime, "\r\n")] = '\0';
        if (strcmp(startTime, "quit") == 0 || strcmp(startTime, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else if (isValidDate(startTime) == ERR_OK) {
            printf("请输入结束时间：");
            char endTime[TIME_LEN];//用户输入的指令
            if (readInput(endTime, sizeof(endTime)) != ERR_OK) return ERR_INPUT;
            endTime[strcspn(endTime, "\r\n")] = '\0';
            if (strcmp(endTime, "quit") == 0 || strcmp(endTime, "q") == 0) {//用户退出指令
                printf("\n退出");
                waitTwoSeconds();
                return ERR_OK;
            } else if (isValidDate(endTime) == ERR_OK) {
                if (user->role == ROLE_USER) {
                    staticPersonalResult(startTime, endTime, list, count);
                } else {
                    staticADMResult(startTime, endTime, list, *userHead, count);
                }
                
            }
        } else {
            printf("输入格式错误，请重新输入。\n");
            pressToContinue();
        }
    }
    return ERR_OK;
}

//统计个人新闻结果
static void staticPersonalResult(const char* start, const char* end, NewsNode* list[], int count) {
    int totalCount = 0;
    int passCount = 0;

    for (int i = 0; i < count; i++) {
        if (isWithinTimeRange(start, end, list[i]) == ERR_OK) {//调用判断函数
            if (list[i]->status == NewsStatus_PASS) {
                passCount++;
            }
            totalCount++;
        }
    }
    printf("在 %s 到 %s 这段时间里，您：\n\n总共提交 %d 条新闻\n\n审核通过 %d 条新闻\n\n",
            start, end, totalCount, passCount);
    pressToContinue();

}

//统计管理员新闻结果
static void staticADMResult(const char* start, const char* end, NewsNode* list[], UserNode* userHead, int count) {
    int maxId = 0;
	for (UserNode* u = userHead; u != NULL; u = u->next) {//获取最大id
        if (u->id > maxId) maxId = u->id;
    }
    
    int* userTotalCount = calloc(maxId + 1, sizeof(int));
    int* userPassCount = calloc(maxId + 1, sizeof(int));
    if (userTotalCount == NULL || userPassCount == NULL) {
        free(userTotalCount);
        free(userPassCount);
        printf("内存分配失败。\n");
        return;
    }
	int totalCount = 0;
	int passCount = 0;
    
    for (int i = 0; i < count; i++) {
        if (isWithinTimeRange(start, end, list[i]) == ERR_OK) {//调用判断函数
            int uid = list[i]->authorId;
            if (list[i]->status == NewsStatus_PASS) {
                userPassCount[list[i]->authorId]++;
                passCount++;
            }
            userTotalCount[list[i]->authorId]++;
            totalCount++;
        }
    }
    for (UserNode* u = userHead; u != NULL; u = u->next) {
        printf("ID： % d | 用户名： % s | 总提交： % d | 审核通过： % d\n",
            u->id, u->name,
            userTotalCount[u->id],
            userPassCount[u->id]);
    }
    dividing_line();
    printf("在 %s 到 %s 这段时间里，全体用户：\n\n总共提交 %d 条新闻\n\n审核通过 %d 条新闻\n\n",
        start, end, totalCount, passCount);
    free(userTotalCount);
    free(userPassCount);
    pressToContinue();

}

//判断新闻是否在时间范围内
static int isWithinTimeRange(const char* start, const char* end, NewsNode* judge) {
    const char* t = NULL;

    if (judge->publishTime[0] != '\0') {
        t = judge->publishTime;
    } else if (judge->submitTime[0] != '\0') {
        t = judge->submitTime;
    } else {
        return ERR_NOT_FOUND;
    }

    if (strncmp(t, start, 10) < 0 || strncmp(t, end, 10) > 0) {
        return ERR_NOT_FOUND;
    }
    return ERR_OK;
}

//管理员新闻管理入口
static int administratorNewsManagementMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead, 
    UserNode** currentUser) {
    
    int running = 1;
    PageState admManagePage = { 1,10 };

    while(running){
        NewsNode* list[MAX_SEARCH_RESULTS];//地址数组
        NewsNode* p = *newsHead;
        int count = 0;
        while (p != NULL) {//录入所有新闻
            list[count++] = p;
            p = p->next;
        }
        p = *deletedHead;
        while (p != NULL) {
            list[count++] = p;
            p = p->next;
        }
        clearScreen();
        printf("------ADM News Management Menu------\n\n");

        printf("youcan：\n1，输入“view”进入浏览列表。\n2，输入“search”进入搜索。\n");
        dividing_line();
        printf("请输入：");
        char command[32];//用户输入的指令
        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
        command[strcspn(command, "\r\n")] = '\0';
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else if (strcmp(command, "view") == 0) {//浏览列表
            int browsing = 1;
            while (browsing) {
                admManagePage.page = 1;
                NewsNode* selected = NULL;

                int result = browseNewsList(list, count, &admManagePage,//调用通用浏览器
                    &selected, STATUE_LIST);

                if (result == ERR_OK_QUIT) {
                    browsing = 0;
                } else if (result != ERR_OK) {
                    printf("浏览器出错，错误码：%d\n", result);
                    pressToContinue();
                    browsing = 0;
                } else if (selected != NULL) {
                    if (selected->deleteBy != 0 || selected->deleteTime[0] != '\0') {
                        // 已删除记录：只读详情 
                        showDeletedNewsDetail(selected, *userHead, *commentHead);
                    } else {
                        int openResult = changeUi(newsHead, currentUser, deletedHead, selected);//调用修改详情
                        if (openResult != ERR_OK) {
                            printf("打开新闻失败，错误码：%d\n", openResult);
                            pressToContinue();
                        }
                    }
                    
                }
            }
        } else if (strcmp(command, "search") == 0) {//搜索界面
            int result = searchManu(newsHead, currentUser, deletedHead,
                userHead, commentHead, list, count, ADM_SEARCH);
            if (result == ERR_OK_QUIT) {
                continue;
            } else if (result == ERR_OK) {
                return ERR_OK;
            } else {
                printf("搜索错误，错误码：%d", result);
                continue;
            }
        
        } else {
            printf("输入格式错误，请重新输入。\n");
            pressToContinue();
        }
    }
    return ERR_OK;
}

//新闻修改详情界面
static int changeUi(NewsNode** newsHead,
    UserNode** currentUser,
    NewsNode** deletedHead,
    NewsNode* target) {

    clearScreen();
    //定义传值变量
    Category finalCategory;
    char command[CONTENT_LEN];
    int decision = 0;
    int running = 1;
    char title[TITLE_LEN];
    char content[CONTENT_LEN];

    //新闻详情
    printf("标题：%s\n", target->title);
    dividing_line();
    printf("正文：%s\n", target->content);
    dividing_line();
    printf("分类：%s\n", categoryText(target->category));
    printf("原状态：%s\n", statusText(target->status));
    printf("提交时间：%s\n", target->submitTime);

    if (target->publishTime[0] != '\0')
        printf("原发布时间：%s\n", target->publishTime);

    printf("评论数：%d\n", target->commentCount);

    dividing_line();
    printf("输入“quit”退出。\n如需修改请依次填写修改后的标题，正文，类型。\n如需删除请输入“delet”。\n");
    while (running) {//循环输入标题
        printf("\n请输入：");
        if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else if (strcmp(command, "delet") == 0) {
            int result = deleteNews(newsHead,deletedHead,*currentUser, target->id);
            if (result != ERR_OK) {
                printf("删除失败，错误码：%d\n", result);
                pressToContinue();
                return result;
            } else {
                printf("删除成功。\n");
                pressToContinue();
                return ERR_OK;
            }
        }
        else {
            int result = isValidTitle(command);//检验标题
            if (result != ERR_OK) {
                printf("输入格式错误，错误码：%d\n", result);
                pressToContinue();
                continue;
            } else {
                strcpy(title, command);
                running = 0;
            }
        }
    }
    running = 1;//循环输入正文
    while (running) {
        int result = inputContent(command, sizeof command, content);//调用循环输入标题
        switch (result) {
        case ERR_OK_QUIT:
            return ERR_OK;break;
        case ERR_OK:
            running = 0;
        default:
            break; // ERR_INPUT 等：保持 running=1，重新输入
        }
    }
    running = 1;//循环输入类型
    while (running) {
        int result = inputCategory(command, sizeof command, &finalCategory);//调用循环输入标题
        switch (result) {
        case ERR_OK_QUIT:
            return ERR_OK;break;
        case ERR_OK:
            running = 0;
        default:
            break; // ERR_INPUT 等：保持 running=1，重新输入
        }
    }

    //调用修改
    int result = modifyNews(*newsHead,*currentUser,target->id,title,content,finalCategory);
    if (result != ERR_OK) {
        printf("修改失败，错误码：%d\n", result);
        pressToContinue();
        return result;
    }

    printf("更改成功！\n");
    pressToContinue();
    return ERR_OK;
}

//被删除新闻详情
static void showDeletedNewsDetail(NewsNode* p,
    UserNode* userHead,
    CommentNode* commentHead) {
    clearScreen();
    printf("标题：%s\n", p->title);
    dividing_line();
    printf("正文：%s\n", p->content);
    dividing_line();
    printf("分类：%s\n", categoryText(p->category));
    printf("原状态：%s\n", statusText(p->status));
    printf("提交时间：%s\n", p->submitTime);

    if (p->publishTime[0] != '\0')
        printf("原发布时间：%s\n", p->publishTime);
    printf("删除时间：%s\n", p->deleteTime);

    UserNode* deleter = findUserById(userHead, p->deleteBy);
    printf("删除者：%s\n", deleter ? deleter->name : "未知用户");
    printf("评论数：%d\n", p->commentCount);

    dividing_line();
    showComment(userHead, commentHead, p->id);
    pressToContinue();
}

//审核入口
static int reviewMenu(UserNode** userHead,
    NewsNode** newsHead,
    NewsNode** deletedHead,
    CommentNode** commentHead,
    UserNode** currentUser) {
        
    int running = 1;
    PageState reviewPage = { 1,10 };

    while(running){
        NewsNode* list[MAX_SEARCH_RESULTS];//地址数组
        NewsNode* p = *newsHead;
        int count = 0;
        while (p != NULL) {//录入待审核新闻
            if(p->status == NewsStatus_UNDER_REVIEW)list[count++] = p;
            p = p->next;
        }

        reviewPage.page = 1;
        
        NewsNode* selected = NULL;

        int result = browseNewsList(list, count, &reviewPage,//调用通用浏览器
            &selected, NORMAL_LIST);

        if (result == ERR_OK_QUIT) {
            return ERR_OK;
        } else if (result != ERR_OK) {
            printf("浏览器出错，错误码：%d\n", result);
            pressToContinue();
        } else if (selected != NULL) {
            int openResult = reviewUi(newsHead, currentUser, selected);//调用审核详情
            if (openResult != ERR_OK) {
                printf("打开新闻失败，错误码：%d\n", openResult);
                pressToContinue();
            }
        }
    }
    return ERR_OK;
}

//审核详情页面
static int reviewUi(NewsNode** newsHead,
    UserNode** currentUser,
    NewsNode* target) {

    clearScreen();
    NewsNode* currentNews = target;//定义传值变量
    Category finalCategory;
    char command[32];
    int decision = 0;
    int running = 1;

    //新闻详情
    printf("%s\n\n", currentNews->title);
    printf("%s\n\n", currentNews->content);
    printf("建议分类：%s\n", categoryText(currentNews->category));
    dividing_line();
    printf("输入“quit”退出。\n依次选择类型与是否通过。\n");
    running = 1;//循环输入类型
    while (running) {
        int result = inputCategory(command, sizeof command, &finalCategory);//调用循环输入标题
        switch (result) {
        case ERR_OK_QUIT:
            return ERR_OK;break;
        case ERR_OK:
            running = 0;
        default:
            break; // ERR_INPUT 等：保持 running=1，重新输入
        }
    }

    while (running) {//循环输入是否通过
        printf("1，输入“1”通过稿件。\n"
            "2，输入“2”退回稿件。\n");
        dividing_line();
        printf("请选择：");
        if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            return ERR_OK;
        } else {
            if (strcmp(command, "1") == 0) {
                decision = 1;   //通过
                break;
            } else if (strcmp(command, "2") == 0) {
                decision = 0;   // 退回，和 reviewNews 的约定一致
                break;
            } else {
                printf("输入格式有误，请重新输入。\n");
            }
        }
    }
    int result = reviewNews(*newsHead, *currentUser, target->id, decision, finalCategory);//按编号打开
    if (result != ERR_OK) {
        printf("审核失败，错误码：%d\n", result);
        pressToContinue();
        return result;
    }

    printf("审核成功！\n");
    pressToContinue();
    return ERR_OK;
}

//用户管理
static int userManagementMenu(UserNode** userHead,
    UserNode** currentUser) {
    
    int running = 1;

    printf("-------------Setting Menu-----------\n");
    printf("未设计界面\n\n");
    dividing_line();
    printf("请输入：");
    char command[EMAIL_LEN];//用户输入的指令
    if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;
    command[strcspn(command, "\r\n")] = '\0';
    if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
        printf("\n退出");
        waitTwoSeconds();
        return ERR_OK;
    }//<---------------------------elseifbalabala

    return ERR_OK;
}

//设置
static int settingMenu(UserNode** userHead) {
    
    int running = 1;

    while(running){
    printf("---------------Setting--------------\n");
    }
    return ERR_OK;
}

//通用浏览器，返回选中新闻指针
static int browseNewsList(NewsNode* list[],
    int count,
    PageState* page,
    NewsNode** selected,
    int showStatus) {

    char command[32];
    int listing = 1;
    while (listing) {
        clearScreen();
        printf("-------------BrowseNewsList---------\n\n");

        //打印新闻列表
        int pageStart = (page->page - 1) * page->pageSize;//每页起始总列表id
        int pageEnd = pageStart + page->pageSize;//每页结束总列表id
        if (pageEnd > count) {
            pageEnd = count;
        }
        if (count == 0) {
            printf("暂无新闻");
        }
        printNewsForBrowse(pageStart, pageEnd, list, showStatus);
        //当前页面
        printf("\n                             %d / %d\n", page->page, pageMaxOf(count, page->pageSize));
        dividing_line();

        printf("You can:\n1，输入“quit”退出。\n"
        );
        if (count != 0) {
            printf("2，输入“news_x”（阿拉伯数字）进入第x个新闻。\n"
                "3，输入“u/d”切换至新闻列表的上一页/下一页。\n");
        }
        dividing_line();
        printf("请输入：");

        if (readInput(command, sizeof(command)) != ERR_OK) return ERR_INPUT;//读取用户输入出错
        if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
            printf("\n退出");
            waitTwoSeconds();
            *selected = NULL;
            return ERR_OK_QUIT;
            //上一页
        } else if (strcmp(command, "u") == 0) {
            turnPage(page, count, -1);
            //下一页
        } else if (strcmp(command, "d") == 0) {
            turnPage(page, count, +1);
            //打开新闻
        } else if (strncmp(command, "news_", 5) == 0) {
            if (count == 0) {
                printf("指令无效，无新闻可打开。\n");
                pressToContinue();
            } else {
                int index = 0;
                int parseResult = parseIndex(command, &index);//检验指令
                if (parseResult == ERR_OK &&
                    index >= 1 &&
                    pageStart + index <= count) {

                    *selected = list[pageStart + index - 1];
                    return ERR_OK;
                } else {
                    printf("输入格式错误。");
                    pressToContinue();
                    continue;
                }
            }
        } else {
            printf("输入无效，请重新输入。");//用户无效命令
            pressToContinue();
        }
    }
    *selected = NULL;
    return ERR_OK_QUIT;
}

//打印浏览器新闻列表
static void printNewsForBrowse(int pageStart, int pageEnd, NewsNode* list[], int showStatus) {
    int number = 1;
    for (int i = pageStart; i < pageEnd; i++, number++) {
        NewsNode* p = list[i];
        if (showStatus == 1) {
            printNewsRow(list[i], number);   // 显示状态 
        } else {
            printf("%d | %s | %s\n", number, p->title, p->publishTime);
        }
    }
}

//打印管理员管理浏览器形态列表
static void printNewsRow(NewsNode* n, int serial) {
    if (n->deleteTime[0] != '\0') {
        printf("%d | [已删除] %s | 原状态：%s | 删除时间：%s\n",
            serial,
            n->title,
            statusText(n->status),
            n->deleteTime);
    } else if (n->publishTime[0] != '\0') {
        printf("%d | [%s] %s | 发布时间：%s\n",
            serial,
            statusText(n->status),
            n->title,
            n->publishTime);
    } else {
        printf("%d | [%s] %s | 提交时间：%s\n",
            serial,
            statusText(n->status),
            n->title,
            n->submitTime);
    }
}



//通用新闻搜索分支界面
static int searchManu(NewsNode** newsHead,
    UserNode** currentUser,
    NewsNode** deletedHead,
    UserNode** userHead,
    CommentNode** commentHead,
    NewsNode* list[],
    int count,
    int kind) {

	int running = 1;
	char command[CONTENT_LEN];//用户输入的指令
    char title[TITLE_LEN];
    char content[CONTENT_LEN];
    char name[NAME_LEN];
    char timeStart[TIME_LEN];
    char timeEnd[TIME_LEN];
    Category category;
    running = 1;
    strcpy(timeStart, "none");
    strcpy(timeEnd, "none");

    while (running) {
        clearScreen();
        printf("-------------Search Menu------------\n\n");
        printf("您可以按：新闻标题、内容关键字，作者名称，时间（段），新闻类型搜索。\n如果不使用该选项进行搜索，请输入none。\n输入“quit”返回主菜单\n\n");
        dividing_line();

        while (running) {//输入标题
            int result = inputTitle(command, sizeof command, title);//调用循环输入标题
            switch (result) {
            case ERR_OK_QUIT:
                return ERR_OK_QUIT;break;
            case ERR_OK:
                running = 0;
            default:break; // ERR_INPUT 等：保持 running=1，重新输入
            }
        }
        running = 1;
        while (running) {//输入正文
            int result = inputContent(command, sizeof command, content);//调用循环输入标题
            switch (result) {
            case ERR_OK_QUIT:
                return ERR_OK_QUIT;break;
            case ERR_OK:
                running = 0;
            default:break; // ERR_INPUT 等：保持 running=1，重新输入
            }
        }
        running = 1;
        while (running) {//循环输入作者名称
            int result = inputName(command, sizeof command, name);//调用循环输入标题
            switch (result) {
            case ERR_OK_QUIT:
                return ERR_OK_QUIT;break;
            case ERR_OK:
                running = 0;
            default:break; // ERR_INPUT 等：保持 running=1，重新输入
            }
        }

        running = 1;
        while (running) {//循环输入时间
            printf("格式：xxxx(年)-xx(月)-xx(日)\n请输入开始/发布时间：");
            if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
            if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
                printf("\n退出");
                waitTwoSeconds();
                return ERR_OK_QUIT;
            } else if (strcmp(command, "none") == 0) {
                strcpy(timeStart, "none");
                running = 0;
            } else {
                int result = isValidDate(command);//检验时间
                if (result != ERR_OK) {
                    printf("输入格式错误，请重新输入日期，例如 2026-11-22。\n");
                    pressToContinue();
                    continue;
                }
                strcpy(timeStart, command);
                printf("如想按发布时间搜索，输入none\n请输入结束时间：");
                if (readInput(command, sizeof command) != ERR_OK) return ERR_INPUT;//读取用户输入出错
                if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
                    printf("\n退出");
                    waitTwoSeconds();
                    return ERR_OK_QUIT;
                } else if (strcmp(command, "none") == 0) {
                    strcpy(timeEnd, timeStart);
                    running = 0;
                } else {
                    int result = isValidDate(command);//检验时间
                    if (result != ERR_OK) {
                        printf("输入格式错误，请重新输入日期，例如 2026-11-22。\n");
                        pressToContinue();
                        continue;
                    }
                    if (strcmp(command, timeStart) < 0) {//检验时间范围是否合理
                        printf("结束日期不能早于开始日期，请重新输入。\n");
                        pressToContinue();
                        continue;
                    }
                    strcpy(timeEnd, command);
                    running = 0;
                }
            }
        }
        running = 1;//循环输入类型
        while (running) {
            int result = inputCategory(command, sizeof command, &category);//调用循环输入标题
            switch (result) {
            case ERR_OK_QUIT:
                return ERR_OK_QUIT;break;
            case ERR_OK:
                running = 0;
            default:
                break; // ERR_INPUT 等：保持 running=1，重新输入
            }
        }
        running = 1;
        NewsNode* back[MAX_SEARCH_RESULTS];
        PageState searchPage = { 1, 10 };

        //调用搜索，填写地址数组

        int  newcount = searchResult(*userHead, title, content, name, timeStart,timeEnd, category, list, back, count);
		
        int browsing = 1;
        while (browsing) {
            NewsNode* selected = NULL;

            int result = browseNewsList(back, newcount, &searchPage,//调用通用浏览列表
                &selected, STATUE_LIST);

            if (result == ERR_OK_QUIT) {
                browsing = 0;
            } else if (result == ERR_OK) {
                if (selected == NULL) {
                    browsing = 0;
                } else {
                    if (kind == MAIN_SEARCH) {
                        int openResult = newsMenu(userHead, newsHead, commentHead,//调用新闻详情
                            currentUser, selected->id);
                        if (openResult != ERR_OK) {
                            printf("打开新闻失败，错误码：%d\n", openResult);
                            pressToContinue();
                        }
                    } else if (kind == PERSON_SEARCH) {
                        showPersonalNews(selected, *userHead, *commentHead);
                    } else if (kind == ADM_SEARCH) {
                        if (selected->deleteBy == 0) {
                            int openResult = changeUi(newsHead, currentUser, deletedHead,
                                selected);//调用修改详情
                            if (openResult != ERR_OK) {
                                printf("打开新闻失败，错误码：%d\n", openResult);
                                pressToContinue();
                            }
                        } else {
                            showDeletedNewsDetail(selected, *userHead, *commentHead);
                        }
                    }
                }
            }
        }
    }
    return ERR_OK_QUIT;

}


//根据关键字搜索新闻,返回新数组数量
static int searchResult(UserNode* userHead,
    const char* title,
    const char* content,
    const char* name,
    const char* timeStart,
    const char* timeEnd,
    Category category,
    NewsNode* results[],
    NewsNode* back[],
    int count) {

    int backCount = 0;

    for (int i = 0; i < count; i++) {
        NewsNode* p = results[i];

        //检查标题，不相同跳过循环
        if (strcmp(title, "none") != 0 &&//strcmp完全相同返回0
            strstr(p->title, title) == NULL) {//strstr找后者在前者第一次出现位置，完全没有返回NULL
            continue;
        }

        //检查正文
        if (strcmp(content, "none") != 0 &&
            strstr(p->content, content) == NULL) {
            continue;
        }

		//检查作者名称
        if (strcmp(name, "none") != 0) {
            UserNode* g = findUserById(userHead, p->authorId);
            if (g == NULL || strstr(g->name, name) == NULL) {
                continue;
            }
        }

		//检查时间范围
        if (strcmp(timeStart, "none") != 0 &&
            strcmp(timeEnd, "none") != 0 &&
            isWithinTimeRange(timeStart, timeEnd, p) != ERR_OK) {
            continue;
        }

		//检查类型
        if (category != Category_NONE && p->category != category) {
            continue;
        }

        if (backCount >= MAX_SEARCH_RESULTS) {
            break;
        }

        back[backCount] = p;//填写地址
        backCount++;
    }

    return backCount;
}



//输入标题
static int inputTitle(char* command, int cmdSize, char* title) {
    printf("请输入标题：");
    if (readInput(command, cmdSize) != ERR_OK) return ERR_INPUT;//读取用户输入出错
    if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
        printf("\n退出");
        waitTwoSeconds();
        return ERR_OK_QUIT;
    } else if (strcmp(command, "none") == 0) {
        strcpy(title, "none");
        return ERR_OK;
    } else {
        int result = isValidTitle(command);//检验标题
        if (result != ERR_OK) {
            printf("输入格式错误，错误码：%d\n", result);
            pressToContinue();
            return ERR_INPUT;
        } else {
            strcpy(title, command);
            return ERR_OK;
        }
    }
}

//输入名称
static int inputName(char* command, int cmdSize, char* name) {
    printf("请输入名称：");
    if (readInput(command, cmdSize) != ERR_OK) return ERR_INPUT;//读取用户输入出错
    if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
        printf("\n退出");
        waitTwoSeconds();
        return ERR_OK_QUIT;
    } else if (strcmp(command, "none") == 0) {
        strcpy(name, "none");
        return ERR_OK;
    } else {
        int result = isValidName(command);//检验标题
        if (result != ERR_OK) {
            printf("输入格式错误，错误码：%d\n", result);
            pressToContinue();
            return ERR_INPUT;
        } else {
            strcpy(name, command);
            return ERR_OK;
        }
    }
}

//输入类型
static int inputCategory(char* command, int cmdSize, Category* category) {
    printf("类型：通知（输入“1”）,公告（输入“2”）,简讯（输入“3”）。\n");
    printf("请输入数字选择类型：");
    if (readInput(command,cmdSize) != ERR_OK) return ERR_INPUT;//读取用户输入出错
    if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
        printf("\n退出");
        waitTwoSeconds();
        return ERR_OK_QUIT;
    } else if (strcmp(command, "none") == 0) {
        *category = Category_NONE;
        return ERR_OK;
    } else {
        int result = isValidCategory(command, category);//检验类型
        if (result != ERR_OK) {
            printf("输入格式错误，错误码：%d\n", result);
            pressToContinue();
            return ERR_INPUT;
        } else {
            return ERR_OK;
        }
    }
}

//输入正文
static int inputContent(char* command, int cmdSize, char* content) {
    printf("请输入正文：");
    if (readInput(command, cmdSize) != ERR_OK) return ERR_INPUT;//读取用户输入出错
    if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {//用户退出指令
        printf("\n退出");
        waitTwoSeconds();
        return ERR_OK_QUIT;
    } else {
        int result = isValidContent(command);//检验正文
        if (result != ERR_OK) {
            printf("输入格式错误，错误码：%d\n", result);
            pressToContinue();
            return ERR_INPUT;
        } else {
            strcpy(content, command);
            return ERR_OK;
        }
    }
}

//用户输入，读取错误返回错误码
static int readInput(char* buf, int size) {
    if (buf == NULL || size <= 0) {
        return ERR_INPUT;
    }

    if (fgets(buf, size, stdin) == NULL) {//唤起输入
        if (ferror(stdin)) {
            printf("读取输入失败，程序退出。\n");
        } else {
            printf("输入结束，程序退出。\n");
        }
        waitTwoSeconds();
        pressToContinue();
        return ERR_INPUT;
    }

    buf[strcspn(buf, "\r\n")] = '\0';
    return ERR_OK;
}

//计算最大页数
static int pageMaxOf(int total, int pageSize) {
if (total <= 0) return 1;
return (total + pageSize - 1) / pageSize;
}

//翻页
static int turnPage(PageState* state, int total, int delta) {
    int pageMax = pageMaxOf(total, state->pageSize);

    if (total == 0) {
        printf("指令无效，不可翻页。\n");
        pressToContinue();
        return 0;
    }
    if (state->page + delta < 1) {
        printf("已经是第一页，不能翻至上一页。\n");
        pressToContinue();
        return 0;
    }
    if (state->page + delta > pageMax) {
        printf("已经是最后一页，不能翻至下一页。\n");
        pressToContinue();
        return 0;
    }
    state->page += delta;
    return 1;
}


//按id找用户
UserNode* findUserById(UserNode* head, int id) {
    UserNode* p = head;//查找新闻
    while (p != NULL) {
        if (p->id == id) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

//清理屏幕
static void clearScreen(void) {
    system("cls");
}

//按键以继续
static void pressToContinue(void) {
    printf("按任意键继续...\n");
    _getch();
}

//等待1秒
static void waitTwoSeconds(void) {
    Sleep(1000);
}
static void dividing_line(void) {
    printf("------------------------------------\n");
}

//启动和结束画面
#define UI_COLOR_DEFAULT 7
#define UI_COLOR_GRAY    8
#define UI_COLOR_GREEN   10
#define UI_COLOR_CYAN    11
#define UI_COLOR_YELLOW  14
#define UI_COLOR_WHITE   15

//设置颜色
static void setUiColor(int color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

//画进度条
static void drawProgressBar(int percent) {
    int filled = percent / 5;

    printf("\r        [");
    for (int i = 0; i < 20; i++) {
        putchar(i < filled ? '#' : '.');
    }
    printf("] %3d%%", percent);
    fflush(stdout);
}

// 启动画面
static void showStartupScreen(void) {
    clearScreen();

    setUiColor(UI_COLOR_CYAN);
    printf("\n\n");
    printf("        #####  #   #  #   #  #####  #   #  #####\n");
    printf("           #   ##  #  ##  #  #      #   #  #\n");
    printf("          #    # # #  # # #  ####   # # #  #####\n");
    printf("         #     #  ##  #  ##  #      ## ##      #\n");
    printf("        #####  #   #  #   #  #####  #   #  #####\n");

    setUiColor(UI_COLOR_YELLOW);
    printf("\n        <> C A M P U S   N E W S   S Y S T E M <>\n");

    setUiColor(UI_COLOR_GRAY);
    printf("        +----------------------------------------------+\n");
    setUiColor(UI_COLOR_WHITE);
    printf("        |    ZN NEWS  |  Version 1.0  |  UTF-8       |\n");
    setUiColor(UI_COLOR_GRAY);
    printf("        +----------------------------------------------+\n\n");

    setUiColor(UI_COLOR_GREEN);
    printf("        [BOOT] Connecting to the news core ...\n");
    for (int p = 0; p <= 100; p += 5) {
        drawProgressBar(p);
        Sleep(40);
    }
    printf("\n");

    setUiColor(UI_COLOR_YELLOW);
    printf("        [ OK ] SYSTEM READY!\n\n");

    setUiColor(UI_COLOR_WHITE);
    printf("        Press any key to enter ZN NEWS ... ");
    _getch();

    setUiColor(UI_COLOR_DEFAULT);
    clearScreen();
}

// 退出画面 
static void showExitScreen(void) {
    clearScreen();

    setUiColor(UI_COLOR_YELLOW);
    printf("\n\n");
    printf("        +----------------------------------------------------------+\n");
    printf("        |                                                          |\n");
    printf("        |         T H A N K   Y O U   F O R   U S I N G            |\n");
    printf("        |                                                          |\n");
    printf("        |             Z N   N E W S   S Y S T E M                  |\n");
    printf("        |                                                          |\n");
    printf("        +----------------------------------------------------------+\n");

    setUiColor(UI_COLOR_CYAN);
    printf("\n                  Every day has a story. Keep reading.\n");

    setUiColor(UI_COLOR_GREEN);
    printf("\n        [SHUTDOWN] Saving the last page ...\n");
    for (int p = 0; p <= 100; p += 5) {
        drawProgressBar(p);
        Sleep(30);
    }
    printf("\n");

    setUiColor(UI_COLOR_YELLOW);
    printf("        [ DONE ] Goodbye! See you next time.\n\n");

    setUiColor(UI_COLOR_DEFAULT);
    Sleep(1200);
}


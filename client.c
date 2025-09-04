#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <stdio.h>
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helper.h"
#include "buffer.h"
#include "requests.h"
#include "parson.h"
#include <stdbool.h>

static void print_error_for_code(int code) {
    switch (code) {
        case 400:
            fprintf(stderr, "ERROR: 400 Bad Request — date invalide sau incomplete\n");
            break;
        case 401:
            fprintf(stderr, "ERROR: 401 Unauthorized — autentificare necesară\n");
            break;
        case 403:
            fprintf(stderr, "ERROR: 403 Forbidden — permisiuni insuficiente\n");
            break;
        case 404:
            fprintf(stderr, "ERROR: 404 Not Found — resursă inexistentă\n");
            break;
        case 409:
            fprintf(stderr, "ERROR: 409 Conflict — resursă deja există sau conflict\n");
            break;
        default:
            if (code >= 500)
                fprintf(stderr, "ERROR: %d Server error\n", code);
            else
                fprintf(stderr, "ERROR: %d Unexpected response\n", code);
    }
}

int main() {
    char *message;
    char *response;
    int sockfd;
    char *session_cookie = NULL;
    bool admin_logged_in = false;
    bool user_logged_in = false;
    char *jwt = NULL;

    while (1) {
        sockfd = open_connection("63.32.125.183", 8081, AF_INET, SOCK_STREAM, 0);
        if (sockfd == -1) {
            fprintf(stderr, "ERROR: Could not open connection\n");
            exit(1);
        }

        char buffer[200];
        fgets(buffer, sizeof(buffer), stdin);

        if (strncmp(buffer, "login_admin", 11) == 0) {
            if (admin_logged_in) {
                printf("ERROR: Already logged in as admin\n");
                continue;
            }

            char username[50];
            char password[50];
            printf("username=");
            scanf("%s", username);
            printf("password=");
            scanf("%s", password);

            fflush(stdin);

            JSON_Value *root_value = json_value_init_object();
            JSON_Object *root_object = json_value_get_object(root_value);

            json_object_set_string(root_object, "username", username);
            json_object_set_string(root_object, "password", password);

            char *json_string = json_serialize_to_string_pretty(root_value);

            message = compute_post_request("63.32.125.183", "/api/v1/tema/admin/login", "application/json", &json_string, 0, NULL, 1, NULL, 0);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            char *p = strstr(response, "Set-Cookie:");
            if (p) {
                p += strlen("Set-Cookie:");
                while (*p == ' ')
                    p++;
                char *semi = strchr(p, ';');
                size_t len = semi ? (size_t)(semi - p) : strlen(p);
                session_cookie = malloc(len + 1);
                strncpy(session_cookie, p, len);
                session_cookie[len] = '\0';
            }

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                admin_logged_in = true;
                printf("SUCCESS: Admin autentificat cu succes\n");
            } else {
                // printf("ERROR: Login failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
            json_free_serialized_string(json_string);
            json_value_free(root_value);
        }
        
        else if (strncmp(buffer, "add_user", 8) == 0) {
            if (!admin_logged_in) {
                printf("ERROR: Unauthorized — require admin login\n");
                continue;
            }

            printf("username=");
            char username[50];
            scanf("%s", username);
            printf("password=");
            char password[50];
            scanf("%s", password);

            fflush(stdin);

            JSON_Value *root_value = json_value_init_object();
            JSON_Object *root_object = json_value_get_object(root_value);

            json_object_set_string(root_object, "username", username);
            json_object_set_string(root_object, "password", password);

            char *json_string = json_serialize_to_string_pretty(root_value);

            char *cookies[] = {session_cookie};

            message = compute_post_request("63.32.125.183", "/api/v1/tema/admin/users", "application/json", &json_string, 0, NULL, 1, cookies, 1);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            char *body = strstr(response, "\r\n\r\n");
            body += 4;

            JSON_Value *root_value2 = json_parse_string(body);
            JSON_Object *root_object2 = json_value_get_object(root_value2);
            const char *user = json_object_get_string(root_object2, "username");

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if ((code == 200 || code == 201) && strcmp(user, "invalid") != 0) {// 200 sau 201 sau 409 sunt bune
                printf("SUCCESS: Utilizator adăugat cu succes\n");
            } else {
                // printf("ERROR: Failed with code %d\n", code);
                print_error_for_code(code);
            }

            close_connection(sockfd);
            json_free_serialized_string(json_string);
            json_value_free(root_value);
        }
        
        else if (strncmp(buffer, "get_users", 9) == 0) {
            if (!admin_logged_in) {
                printf("ERROR: Unauthorized — require admin login\n");
                continue;
            }

            char *cookies[] = {session_cookie};
            message = compute_get_request("63.32.125.183", "/api/v1/tema/admin/users", NULL, 0, NULL, cookies, 1);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            char *body = strstr(response, "\r\n\r\n");
            body += 4;

            JSON_Value *root_value = json_parse_string(body);
            JSON_Object *root_object = json_value_get_object(root_value);
            JSON_Array *array = json_object_get_array(root_object, "users");
            int array_size = json_array_get_count(array);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Lista utilizatorilor\n");
                for (size_t i = 0; i < array_size; i++) {
                    JSON_Object *user_object = json_array_get_object(array, i);
                    const char *username = json_object_get_string(user_object, "username");
                    const char *password = json_object_get_string(user_object, "password");
                    printf("#%zu %s:%s\n", i + 1, username, password);
                }                

            } else {
                // printf("ERROR: Get users failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
            json_value_free(root_value);
        }
        
        else if (strncmp(buffer, "delete_user", 11) == 0) {
            if (!admin_logged_in) {
                printf("ERROR: Unauthorized — require admin login\n");
                continue;
            }

            printf("username=");
            char username[50];
            scanf("%s", username);

            fflush(stdin);

            char url[100];
            snprintf(url, sizeof(url),
                    "/api/v1/tema/admin/users/%s",
                    username);

            char *cookies[] = {session_cookie};

            message = compute_delete_request("63.32.125.183", url, NULL, 0, NULL, cookies, 1);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200 || code == 201 || code == 409) {// 200 sau 201 sau 409 sunt bune
                printf("SUCCESS: Utilizator sters\n");
            } else {
                // printf("ERROR: Add user failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
        }
        
        else if (strncmp(buffer, "login", 5) == 0) {
            if (user_logged_in) {
                printf("ERROR: Already logged in as user\n");
                continue;
            }

            printf("admin_username=");
            char admin_username[50];
            scanf("%s", admin_username);
            printf("username=");
            char username[50];
            scanf("%s", username);
            printf("password=");
            char password[50];
            scanf("%s", password);
            fflush(stdin);

            JSON_Value *root_value = json_value_init_object();
            JSON_Object *root_object = json_value_get_object(root_value);

            json_object_set_string(root_object, "admin_username", admin_username);
            json_object_set_string(root_object, "username", username);
            json_object_set_string(root_object, "password", password);

            char *json_string = json_serialize_to_string_pretty(root_value);

            message = compute_post_request("63.32.125.183", "/api/v1/tema/user/login", "application/json", &json_string, 0, NULL, 1, NULL, 0);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Autentificare reușită\n");

                char *p = strstr(response, "Set-Cookie:");
                if (p) {
                    p += strlen("Set-Cookie:");
                    while (*p == ' ') p++;
                    char *semi = strchr(p, ';');
                    size_t len = semi ? (size_t)(semi - p) : strlen(p);
                    if (session_cookie) free(session_cookie);
                    session_cookie = malloc(len+1);
                    strncpy(session_cookie, p, len);
                    session_cookie[len] = '\0';
                }

                user_logged_in = true;

            } else {
                // printf("ERROR: Login failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
            json_free_serialized_string(json_string);
            json_value_free(root_value);
        }

        else if (strncmp(buffer, "get_access", 10) == 0) {
            if (!user_logged_in) {
                printf("ERROR: Please log in as user first\n");
                continue;
            }

            char *cookies[] = {session_cookie};
            message = compute_get_request("63.32.125.183", "/api/v1/tema/library/access", NULL, 0, NULL, cookies, 1);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Token JWT primit\n");
            } else {
                // printf("ERROR: Get access failed\n");
                print_error_for_code(code);
            }

            char *body = basic_extract_json_response(response);
            JSON_Value *root_value = json_parse_string(body);
            JSON_Object *root_object = json_value_get_object(root_value);
            jwt = (char*)json_object_get_string(root_object, "token");

            close_connection(sockfd);
        }

        else if (strncmp(buffer, "get_movies", 10) == 0) {
            if (!jwt) {
                printf("ERROR: No library access — get_access first\n");
                continue;
            }

            message = compute_get_request("63.32.125.183", "/api/v1/tema/library/movies", NULL, 1, jwt, NULL, 0);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Lista filmelor\n");

                char *body = strstr(response, "\r\n\r\n");
                body += 4;

                JSON_Value *root_value = json_parse_string(body);
                JSON_Object *root_object = json_value_get_object(root_value);
                JSON_Array *movies = json_object_get_array(root_object, "movies");
                size_t n = json_array_get_count(movies);

                // Afişăm fiecare film
                for (size_t i = 0; i < n; i++) {
                    JSON_Object *m = json_array_get_object(movies, i);
                    int id = (int)json_object_get_number(m, "id");
                    const char *title = json_object_get_string(m, "title");
                    printf("#%d %s\n", id, title);
                }

                json_value_free(root_value);

            } else {
                // printf("ERROR: Get movies failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
        }

        else if (strncmp(buffer, "add_movie_to_collection", 23) == 0) {
            if (!jwt) {
                printf("ERROR: No library access — get_access first\n");
                continue;
            }

            int collection_id;
            printf("collection_id=");
            fflush(stdout);
            scanf("%d", &collection_id);
            int movie_id;
            printf("movie_id=");
            fflush(stdout);
            scanf("%d", &movie_id);

            char url[100];
            snprintf(url, sizeof(url),
                    "/api/v1/tema/library/collections/%d/movies",
                    collection_id);

            JSON_Value *root_value = json_value_init_object();
            JSON_Object *root_object = json_value_get_object(root_value);
            json_object_set_number(root_object, "id", movie_id);
            char *json_string = json_serialize_to_string_pretty(root_value);

            message = compute_post_request("63.32.125.183", url, "application/json", &json_string, 1, jwt, 1, NULL, 0);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200 || code == 201) {// 200 sau 201 sunt bune
                printf("SUCCESS: Film adăugat în colecție\n");
            } else {
                // printf("ERROR: Add movie to collection failed\n");
                print_error_for_code(code);
            }
            
            close_connection(sockfd);
            json_free_serialized_string(json_string);
            json_value_free(root_value);
        }

        else if (strncmp(buffer, "add_movie", 9) == 0) {
            if (!jwt) {
                printf("ERROR: No library access — get_access first\n");
                continue;
            }
            JSON_Value *root_value = json_value_init_object();
            JSON_Object *root_object = json_value_get_object(root_value);
            char buf[256];

            printf("title = ");
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            json_object_set_string(root_object, "title", buf);

            printf("year = ");
            fgets(buf, sizeof(buf), stdin);
            int y = atoi(buf);
            json_object_set_number(root_object, "year", y);

            printf("description = ");
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            json_object_set_string(root_object, "description", buf);

            printf("rating = ");
            fgets(buf, sizeof(buf), stdin);
            double r = atof(buf);
            json_object_set_number(root_object, "rating", r);


            char *json_string = json_serialize_to_string_pretty(root_value);

            message = compute_post_request("63.32.125.183", "/api/v1/tema/library/movies", "application/json", &json_string, 1, jwt, 1, NULL, 0);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200 || code == 201) {// 200 sau 201 sunt bune
                printf("SUCCESS: Film adăugat\n");
            } else {
                // printf("ERROR: Add movie failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
        }

        else if (strncmp(buffer, "get_movie", 9) == 0) {
            if (!jwt) {
                printf("ERROR: No library access — get_access first\n");
                continue;
            }

            printf("id=");
            char id[50];
            scanf("%s", id);

            fflush(stdin);

            char url[100];
            snprintf(url, sizeof(url),
                    "/api/v1/tema/library/movies/%d",
                    atoi(id));

            message = compute_get_request("63.32.125.183", url, NULL, 1, jwt, NULL, 0);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Detalii film\n");

                char *body = strstr(response, "\r\n\r\n");
                body += 4;

                JSON_Value *root_value = json_parse_string(body);
                JSON_Object *m = json_value_get_object(root_value);

                const char *title = json_object_get_string(m, "title");
                double year = json_object_get_number(m, "year");
                const char *description = json_object_get_string(m, "description");
                const char* rating = json_object_get_string(m, "rating");

                printf("{\n");
                printf("title: %s\n", title);
                printf("year: %d\n", (int)year);
                printf("description: %s\n", description);
                printf("rating: %s\n", rating);
                printf("}\n");

                // Cleanup
                json_value_free(root_value);

            } else {
                // printf("ERROR: Get movie failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
        }

        else if (strncmp(buffer, "update_movie", 12) == 0) {
            JSON_Value *root_value = json_value_init_object();
            JSON_Object *root_object = json_value_get_object(root_value);
            char buf[256];

            printf("id=");
            fflush(stdout);
            fgets(buf, sizeof(buf), stdin);
            int id = atoi(buf);

            printf("title=");
            fflush(stdout);
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            json_object_set_string(root_object, "title", buf);

            printf("year=");
            fflush(stdout);
            fgets(buf, sizeof(buf), stdin);
            int y = atoi(buf);
            json_object_set_number(root_object, "year", y);

            printf("description=");
            fflush(stdout);
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            json_object_set_string(root_object, "description", buf);

            printf("rating=");
            fflush(stdout);
            fgets(buf, sizeof(buf), stdin);
            double r = atof(buf);
            json_object_set_number(root_object, "rating", r);

            char *json_string = json_serialize_to_string_pretty(root_value);

            char url[100];
            snprintf(url, sizeof(url),
                    "/api/v1/tema/library/movies/%d",
                    id);

            message = compute_put_request("63.32.125.183", url, "application/json", &json_string, 1, 1, jwt, NULL, 0);
            send_to_server(sockfd, message);

            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200 || code == 201) {
                printf("SUCCESS: Film actualizat\n");
            } else {
                // printf("ERROR: Update movie failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
            json_free_serialized_string(json_string);
        }

        else if (strncmp(buffer, "delete_movie_from_collection", 28) == 0) {
            if (!jwt) {
                printf("ERROR: No library access — get_access first\n");
                continue;
            }

            int collection_id;
            printf("collection_id=");
            fflush(stdout);
            scanf("%d", &collection_id);

            int movie_id;
            printf("movie_id=");
            fflush(stdout);
            scanf("%d", &movie_id);

            char url[100];
            snprintf(url, sizeof(url),
                    "/api/v1/tema/library/collections/%d/movies/%d",
                    collection_id, movie_id);

            char *cookies[] = {session_cookie};

            message = compute_delete_request("63.32.125.183", url, NULL, 1, jwt, cookies, 1);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Film șters din colecție\n");
            } else {
                // printf("ERROR: Delete movie from collection failed\n");
                print_error_for_code(code);
            }
        }

        else if (strncmp(buffer, "delete_movie", 12) == 0) {
            if (!jwt) {
                printf("ERROR: No library access — get_access first\n");
                continue;
            }

            printf("id=");
            char id[50];
            scanf("%s", id);

            fflush(stdin);

            char url[100];
            snprintf(url, sizeof(url),
                    "/api/v1/tema/library/movies/%d",
                    atoi(id));

            message = compute_delete_request("63.32.125.183", url, NULL, 1, jwt, NULL, 0);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Film șters cu succes\n");

            } else {
                // printf("ERROR: Get movie failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
        }


        else if (strncmp(buffer, "get_collections", 15) == 0) {
            if (!jwt) {
                printf("ERROR: No library access — get_access first\n");
                continue;
            }

            char *cookies[] = {session_cookie};
            message = compute_get_request("63.32.125.183", "/api/v1/tema/library/collections", NULL, 1, jwt, cookies, 1);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Lista colecțiilor\n");

                char *body = strstr(response, "\r\n\r\n");
                body += 4;

                JSON_Value *root_value = json_parse_string(body);
                JSON_Object *root_object = json_value_get_object(root_value);
                JSON_Array *collections = json_object_get_array(root_object, "collections");
                size_t n = json_array_get_count(collections);

                for (size_t i = 0; i < n; i++) {
                    JSON_Object *m = json_array_get_object(collections, i);
                    int id = (int)json_object_get_number(m, "id");
                    const char *title = json_object_get_string(m, "title");
                    printf("#%d: %s\n", id, title);
                }

                json_value_free(root_value);

            } else {
                // printf("ERROR: Get collections failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
        }

        else if (strncmp(buffer, "get_collection", 14) == 0) {
            if (!jwt) {
                printf("ERROR: No library access — get_access first\n");
                continue;
            }

            printf("id=");
            fflush(stdout);
            int id;
            scanf("%d", &id);

            char url[100];
            snprintf(url, sizeof(url),
                    "/api/v1/tema/library/collections/%d",
                    id);

            char *cookies[] = {session_cookie};

            message = compute_get_request("63.32.125.183", url, NULL, 1, jwt, cookies, 1);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Detalii colecție\n");

                char *body = strstr(response, "\r\n\r\n");
                body += 4;

                JSON_Value *root_value = json_parse_string(body);
                JSON_Object *m = json_value_get_object(root_value);

                const char *title = json_object_get_string(m, "title");
                const char *owner = json_object_get_string(m, "owner");
                JSON_Array *movies = json_object_get_array(m, "movies");
                size_t n = json_array_get_count(movies);

                printf("{\n");
                printf("title: %s\n", title);
                printf("owner: %s\n", owner);
                for (size_t i = 0; i < n; i++) {
                    JSON_Object *m = json_array_get_object(movies, i);
                    int id_film = (int)json_object_get_number(m, "id");
                    const char *title = json_object_get_string(m, "title");
                    printf("#%d: %s\n", id_film, title);
                }

                json_value_free(root_value);

            } else {
                // printf("ERROR: Get collection failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
        }

        else if (strncmp(buffer, "add_collection", 14) == 0) {
            if (!jwt) {
                printf("ERROR: No library access — get_access first\n");
                continue;
            }

            JSON_Value *root_value = json_value_init_object();
            JSON_Object *root_object = json_value_get_object(root_value);

            char buf[256];
            printf("title=");
            fflush(stdout);
            fgets(buf, sizeof(buf), stdin);
            buf[strcspn(buf, "\n")] = '\0';
            json_object_set_string(root_object, "title", buf); 
            char *json_string = json_serialize_to_string_pretty(root_value);   

            int num_movies;
            printf("num_movies=");
            fflush(stdout);
            scanf("%d", &num_movies); 
            int *movies = malloc(num_movies * sizeof(int));
            for (int i = 0; i < num_movies; i++) {
                printf("movie_id[%d]=", i);
                scanf("%d", &movies[i]);
            }
            
            char *cookies[] = {session_cookie};
            message = compute_post_request("63.32.125.183", "/api/v1/tema/library/collections", "application/json", &json_string, 1, jwt, 1, cookies, 1);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            char *body = strstr(response, "\r\n\r\n");
            body += 4;

            JSON_Value *root_value3 = json_parse_string(body);
            JSON_Object *root_object3 = json_value_get_object(root_value3);
            int id_collection = (int)json_object_get_number(root_object3, "id");

            int code = 0, done = 1;
            sscanf(response, "%*s %d", &code);
            if (code == 200 || code == 201) {// 200 sau 201 sunt bune
                for (size_t i = 0; i < num_movies; i++) {
                    sockfd = open_connection("63.32.125.183", 8081, AF_INET, SOCK_STREAM, 0);

                    JSON_Value *root_value2 = json_value_init_object();
                    JSON_Object *root_object2 = json_value_get_object(root_value2);
                    json_object_set_number(root_object2, "id", movies[i]);
                    char *json_string2 = json_serialize_to_string_pretty(root_value2);

                    char url[100];
                    snprintf(url, sizeof(url),
                            "/api/v1/tema/library/collections/%d/movies",
                            id_collection);

                    message = compute_post_request("63.32.125.183", url, "application/json", &json_string2, 1, jwt, 1, NULL, 0);
                    send_to_server(sockfd, message);
                    response = receive_from_server(sockfd);
                    // printf("%s\n", response);

                    int code1 = 0;
                    sscanf(response, "%*s %d", &code1);
                    if (code1 != 200 && code1 != 201) {// 200 sau 201 sunt bune
                        done = 0;
                    }

                    close_connection(sockfd);
                    json_free_serialized_string(json_string2);
                    json_value_free(root_value2);
                }

            } else {
                done = 0;
            }

            printf("done: %d\n", done);

            if (done) {
                printf("SUCCESS: Colecție adăugată\n");
            } else {
                printf("ERROR: Add collection failed\n");;
            }

            close_connection(sockfd);
            json_free_serialized_string(json_string);
            json_value_free(root_value);
            json_value_free(root_value3);
            free(movies);
        }

        else if (strncmp(buffer, "logout_admin", 11) == 0) {
            if (!admin_logged_in) {
                printf("ERROR: Already logged out as admin\n");
                continue;
            }

            char *cookies[] = {session_cookie};
            message = compute_get_request("63.32.125.183", "/api/v1/tema/admin/logout", NULL, 0, NULL, cookies, 1);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Admin delogat\n");
                admin_logged_in = false;
                session_cookie = NULL;
            } else {
                // printf("ERROR: Logout failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
        }

        else if (strncmp(buffer, "logout", 6) == 0) {
            if (!user_logged_in) {
                printf("ERROR: Already logged out as user\n");
                continue;
            }

            char *cookies[] = {session_cookie};
            message = compute_get_request("63.32.125.183", "/api/v1/tema/user/logout", NULL, 0, NULL, cookies, 1);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Utilizator delogat\n");
                user_logged_in = false;
                session_cookie = NULL;
            } else {
                // printf("ERROR: Logout failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
        }

        else if (strncmp(buffer, "delete_collection", 17) == 0) {
            if (!jwt) {
                printf("ERROR: No library access — get_access first\n");
                continue;
            }

            int collection_id = 0;
            printf("id=");
            fflush(stdout);
            scanf("%d", &collection_id);

            char url[100];
            snprintf(url, sizeof(url),
                    "/api/v1/tema/library/collections/%d",
                    collection_id);

            message = compute_delete_request("63.32.125.183", url, NULL, 1, jwt, NULL, 1);
            send_to_server(sockfd, message);
            response = receive_from_server(sockfd);
            // printf("%s\n", response);

            int code = 0;
            sscanf(response, "%*s %d", &code);
            if (code == 200) {
                printf("SUCCESS: Colecție ștearsă\n");
            } else {
                // printf("ERROR: Delete collection failed\n");
                print_error_for_code(code);
            }

            close_connection(sockfd);
        }

        else if (strncmp(buffer, "exit", 4) == 0) {
            close_connection(sockfd);
            if (session_cookie) free(session_cookie);
            if (jwt) free(jwt);
            break;
        }
    }

    return 0;
}
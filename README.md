# Web-Client

## About

Acest client C ofera o interfata REST completa pentru administrarea si utilizarea unei biblioteci de filme. Proiectul se bazeaza pe implementarile din laboratoarele anterioare, unde fisierele helper.c si versiunea de baza a lui requests.c (fara metodele DELETE si PUT) au fost preluate integral. Ulterior, au fost extinse capabilitatile standard prin adaugarea functiilor pentru operatiile DELETE si PUT, asigurand astfel suport complet pentru toate metodele HTTP principale.

Clientul ruleaza intr-o bucla interactiva, citind comenzi de la utilizator, trimitand cereri HTTP catre server si afisand raspunsurile. Toate operatiile respecta principiile REST: resurse clare identificate prin URL-uri, metode HTTP adecvate, reprezentari JSON in corpul cererilor si raspunsurilor si gestionarea codurilor de status.

## Functii admin

Pentru rolul de administrator, clientul ofera comenzi pentru autentificare, gestionarea utilizatorilor si deconectare. Autentificarea (login_admin) implica citirea credentialelor de la consola, crearea unui obiect JSON cu Parson si trimiterea prin POST la /api/v1/tema/admin/login. Serverul returneaza un cookie de sesiune, extras automat si folosit in header-ul Cookie pentru cererile ulterioare. Erorile sunt centralizate in print_error_for_code.

Operatiile de administrare a utilizatorilor includ:
* Adaugarea de utilizatori (add_user) prin POST la /api/v1/tema/admin/users cu JSON ce contine username si password.
* Listarea utilizatorilor (get_users) prin GET la acelasi endpoint si parsarea unui array JSON users.
* Stergerea unui utilizator (delete_user) prin DELETE la /api/v1/tema/admin/users/{username}.
* Incheierea sesiunii de administrator se face cu comanda deconectare (logout_admin), o cerere GET la /api/v1/tema/admin/logout care invalideaza cookie-ul de sesiune.

## Functii user

Autentificarea utilizatorilor (login) presupune trimiterea unui JSON cu admin_username, username si password prin POST la /api/v1/tema/user/login. Dupa succes, se obtine tot prin header un cookie de sesiune. Pentru accesul la biblioteca, comanda get_access face un GET la /api/v1/tema/library/access si primeste un token JWT in corpul JSON.

Cu acest JWT, clientul realizeaza toate operatiile CRUD pe filme:
* get_movies, add_movie, get_movie, update_movie, delete_movie.
* Fiecare cerere include header-ul Authorization: Bearer  si tratarea codurilor HTTP corespunzatoare.

Deconectarea utilizatorului (logout) se realizeaza prin GET la /api/v1/tema/user/logout, invalidand cookie-ul.

## Functii pentru filme

Filmul reprezinta unitatea de baza a acestei aplicatii si este gestionat printr-o serie de operatii CRUD expuse prin API-ul REST. Fiecare film este reprezentat ca un obiect JSON cu urmatoarele campuri: id (numeric, generat de server), title (string), year (numeric), description (string) si rating (numeric). Structura JSON faciliteaza schimbul de date cu serverul si parsarea simpla in client cu biblioteca Parson.

Operatiile principale asupra filmelor includ:
* Citirea listei de filme disponibile (get_movies), printr-un GET la /api/v1/tema/library/movies cu header HTTP Authorization: Bearer . Raspunsul contine un array JSON de obiecte film.
* Adaugarea unui film nou (add_movie) prin POST la acelasi endpoint, trimitand in body un JSON completat cu campurile specifice.
* Preluarea detaliilor unui film (get_movie) prin GET la /api/v1/tema/library/movies/{id} si afisarea campurilor sale.
* Actualizarea unui film existent (update_movie) prin PUT la acelasi URL cu JSON-ul complet al filmului in body.
* Stergerea unui film (delete_movie) prin DELETE la /api/v1/tema/library/movies/{id}.

Fiecare cerere include validarea statusului HTTP si tratarea erorilor prin functia print_error_for_code, care acopera coduri precum 400, 401, 403, 404, 409 si erori de server. Utilizarea JSON-urilor si metodele HTTP adecvate asigura conformitatea REST si interoperabilitate.

## Functii pentru colectii

Gestionarea colectiilor de filme adauga un nivel suplimentar:
* Operatiunea de listare a colectiilor (get_collections) trimite un GET la /api/v1/tema/library/collections cu JWT si cookie in header. Raspunsul contine un array JSON collections, iar clientul parseaza acest array si afiseaza pentru fiecare colectie identificatorul id si titlul title.
* Pentru a obtine detalii despre o colectie specifica, get_collection executa un GET la /api/v1/tema/library/collections/{id}. In corpul JSON al raspunsului sunt prezente title, owner si un array movies care contine obiecte film. Clientul afiseaza titlul colectiei, proprietarul si lista filmelor asociate, prezentand pentru fiecare film cate id-ul si titlul.
* Crearea unei colectii noi (add_collection) se desfasoara in doua etape. Mai intai, clientul trimite un POST la /api/v1/tema/library/collections cu un JSON care contine campul title. Serverul returneaza un obiect JSON cu noul id al colectiei. Apoi, pentru fiecare identificator de film furnizat de utilizator, clientul deschide o noua conexiune si trimite cate o cerere POST la /api/v1/tema/library/collections/{collection_id}/movies, incluzand in body un JSON simplu cu id egal cu movie_id. Daca toate cererile returneaza codurile 200 sau 201, procesul este considerat un succes; in caz contrar, clientul raporteaza un esec general.
* Adaugarea si stergerea unui film intr-o colectie pot fi realizate si independent, prin add_movie_to_collection (POST la /api/v1/tema/library/collections/{collection_id}/movies) si delete_movie_from_collection (DELETE la /api/v1/tema/library/collections/{collection_id}/movies/{movie_id}), cu JWT si cookie incluse in header.
* Pentru eliminarea completa a unei colectii, comanda delete_collection trimite un DELETE la /api/v1/tema/library/collections/{id}. Raspunsul este verificat pentru codurile de succes, iar erorile sunt tratate de print_error_for_code.

JSON-urile sunt create cu Parson, JWT-ul si cookie-urile sunt incluse acolo unde este necesar, iar erorile HTTP sunt tratate uniform, asigurand un client robust si conform REST.

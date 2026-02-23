# Hanging Castle: Arhitectură și Efecte Atmosferice în Grafica pe Calculator

## 1. Descrierea Proiectului
Proiectul **Hanging Castle** reprezintă o aplicație de simulare grafică 3D complexă, dezvoltată în cadrul disciplinei de *Prelucrare Grafică* la Universitatea Tehnică din Cluj-Napoca. Aplicația redă un mediu fantastic compus din insule plutitoare, un castel central și elemente dinamice (dragoni), punând accent pe tehnici avansate de iluminare, sisteme de camere și simularea mediului înconjurător.

## 2. Arhitectura și Tehnologii Utilizate
Proiectul este construit pe baza API-ului grafic **OpenGL**, utilizând un pipeline modern de randare.

### 2.1. Componente Tehnice
* **Limbaj de programare**: C++ pentru logica de control și gestionarea resurselor.
* **GLSL (OpenGL Shading Language)**: Utilizat pentru implementarea shaderelor de vertex și fragment, permițând calculul iluminării și al efectelor vizuale în timp real.
* **Biblioteci externe**: 
    * `GLFW` și `GLEW` pentru gestionarea ferestrelor și a contextului OpenGL.
    * `GLM` pentru operații matematice complexe (matrici de transformare, proiecții).
    * `assimp` pentru încărcarea modelelor 3D complexe.

## 3. Module și Funcționalități Implementate
Aplicația integrează mai multe sisteme avansate pentru a crea o experiență imersivă:

### 3.1. Sistem Avansat de Cameră și Navigare
* **Moduri de vizualizare**: Include o cameră de tip *First-Person* pentru explorare liberă și un sistem de cinematică bazat pe **curbe spline Catmull-Rom**, care permite camerei să urmeze o traiectorie fluidă, predefinită.

### 3.2. Simularea Dinamică a Mediului (Environmental System)
* **Ciclu Zi-Noapte**: Implementarea unei tranziții line între diferite stări ale zilei, afectând culoarea cerului prin tehnica de *Skybox* și intensitatea luminii direcționale (Soarele/Luna).
* **Sistem de Ceață (Fog)**: Adăugarea profunzimii vizuale prin ceață exponențială, a cărei densitate și culoare se modifică în funcție de momentul zilei.

### 3.3. Iluminare și Efecte Speciale
* **Modelul Phong**: Calcularea iluminării utilizând componentele ambientală, difuză și speculară.
* **Surse de Lumină Multiple**: Utilizarea de *Directional Light* pentru soare și *Point Lights* poziționate strategic (ex: în gura dragonilor sau în portal) pentru efecte locale.
* **Shadow Mapping**: Implementarea umbrelor dinamice pentru a spori realismul obiectelor în raport cu sursa principală de lumină.

## 4. Detalii de Implementare și Optimizare
* **Instancing**: Utilizat pentru randarea eficientă a obiectelor repetitive (cum sunt insulele plutitoare), reducând numărul de apeluri de desenare (*draw calls*).
* **Animații**: Dragonii urmează traiectorii circulare calculate matematic, simulând un zbor natural deasupra castelului.
* **Interfață de Debug**: Integrarea unor comenzi de la tastatură pentru controlul direct al parametrilor scenei (activare/dezactivare umbre, mod wireframe, controlul vitezei timpului).

## 5. Direcții de Dezvoltare Viitoare
* Implementarea efectului de **Bloom** pentru obiectele luminoase.
* Adăugarea unui sistem de particule instanțiate pentru foc și scântei.
* Optimizarea prin **View Frustum Culling** pe CPU pentru a permite extinderea scenei.

## 6. Echipa de Dezvoltare
Proiectul a fost realizat de:
* **Tar Ivett-Dora** (Grupa 30235)

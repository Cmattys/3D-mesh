#include "Fill_Vector.h"
#include "FileReader.h"
#include <vector>
#include <array>
#include <iostream>
#include <algorithm>

Fill_Vector::Fill_Vector(FileReader& reader_name) : reader(reader_name) {
}

void Fill_Vector::export_size() {
    std::string current_line;
    std::string keyword = "Vertices";
    std::string number = "0123456789";
    bool etat = true;

    // On cherche la ligne avec "Vertices" pour récupérer le nombre total de sommets
    while (etat) {
        current_line = reader.Readline();
        if (current_line == "<FIN_DE_FICHIER>") return;
        if (current_line.find(keyword) != std::string::npos) {
            etat = false;
        }
    }

    int pos = current_line.find_first_of(number);
    Vertex_count = std::stoi(current_line.substr(pos));

    std::cout << "Vertex : " << Vertex_count << std::endl;
    Point.resize(Vertex_count);

    // Même chose pour les faces
    keyword = "Faces";
    etat = true;
    while (etat) {
        current_line = reader.Readline();
        if (current_line == "<FIN_DE_FICHIER>") return;
        if (current_line.find(keyword) != std::string::npos) {
            etat = false;
        }
    }

    pos = current_line.find_first_of(number);
    Face_count = std::stoi(current_line.substr(pos));

    std::cout << "Face : " << Face_count << std::endl;
    Face.resize(Face_count);
}

void Fill_Vector::export_data() {
    export_size();
    std::string current_line;

    int space1, space2, space3;
    std::string str_x, str_y, str_z;
    float x, y, z;

    // --- Lecture des sommets (uniquement "v ", on ignore "vn", "vt", etc.) ---
    int i = 0;
    while (i < Vertex_count) {
        current_line = reader.Readline();
        if (current_line == "<FIN_DE_FICHIER>") break;

        if (current_line.substr(0, 2) != "v ") {
            continue;
        }

        space1 = current_line.find(' ');
        space2 = current_line.find(' ', space1 + 1);
        space3 = current_line.find(' ', space2 + 1);

        str_x = current_line.substr(space1 + 1, space2 - space1 - 1);
        str_y = current_line.substr(space2 + 1, space3 - space2 - 1);
        str_z = current_line.substr(space3 + 1);

        x = std::stof(str_x);
        y = std::stof(str_y);
        z = std::stof(str_z);

        Point[i] = {x, y, z};
        i++;
    }

    // --- Lecture des faces (uniquement "f ") ---
    int f1, f2, f3;
    i = 0;
    while (i < Face_count) {
        current_line = reader.Readline();
        if (current_line == "<FIN_DE_FICHIER>") break;

        if (current_line.substr(0, 2) != "f ") {
            continue;
        }

        space1 = current_line.find(' ');
        space2 = current_line.find(' ', space1 + 1);
        space3 = current_line.find(' ', space2 + 1);

        str_x = current_line.substr(space1 + 1, space2 - space1 - 1);
        str_y = current_line.substr(space2 + 1, space3 - space2 - 1);
        str_z = current_line.substr(space3 + 1);

        // std::stoi s'arrête au '/', donc ça gère aussi "f 12//12" ou "f 12/1/12"
        f1 = std::stoi(str_x);
        f2 = std::stoi(str_y);
        f3 = std::stoi(str_z);

        Face[i] = {f1, f2, f3};
        i++;
    }

    // Tri lexicographique des faces
    std::sort(Face.begin(), Face.end(),
        [](const std::array<int, 3>& a, const std::array<int, 3>& b) {
            if (a[0] != b[0]) return a[0] < b[0];
            if (a[1] != b[1]) return a[1] < b[1];
            return a[2] < b[2];
        }
    );
}

const std::vector<std::array<float, 3>>& Fill_Vector::getPoints() const {
    return Point;
}

const std::vector<std::array<int, 3>>& Fill_Vector::getFaces() const {
    return Face;
}
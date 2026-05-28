#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include <utility>
#include <vector>
using namespace std;

using Cell = pair<int, int>;

int h, w;
vector<string> grid;

string canonicalForm(const vector<Cell>& component) {
    vector<string> forms;

    for (int rotation = 0; rotation < 4; rotation++) {
        vector<Cell> transformed;

        for (auto [r, c] : component) {
            int x, y;

            if (rotation == 0) {
                x = r;
                y = c;
            } else if (rotation == 1) {
                x = c;
                y = -r;
            } else if (rotation == 2) {
                x = -r;
                y = -c;
            } else {
                x = -c;
                y = r;
            }

            transformed.push_back({x, y});
        }

        int minX = transformed[0].first;
        int minY = transformed[0].second;

        for (auto [x, y] : transformed) {
            minX = min(minX, x);
            minY = min(minY, y);
        }

        for (auto& [x, y] : transformed) {
            x -= minX;
            y -= minY;
        }

        sort(transformed.begin(), transformed.end());

        string encoded;
        for (auto [x, y] : transformed) {
            encoded += to_string(x) + "," + to_string(y) + ";";
        }

        forms.push_back(encoded);
    }

    return *min_element(forms.begin(), forms.end());
}

bool touchesComponent(int r, int c, const vector<Cell>& component) {
    for (auto [x, y] : component) {
        if (abs(r - x) + abs(c - y) == 1) {
            return true;
        }
    }

    return false;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> h >> w;
    grid.resize(h);

    for (int i = 0; i < h; i++) {
        cin >> grid[i];
    }

    vector<vector<bool>> used(h, vector<bool>(w, false));
    set<string> organisms;

    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            if (grid[i][j] != '1' || used[i][j]) {
                continue;
            }

            vector<Cell> component;
            component.push_back({i, j});
            used[i][j] = true;

            bool changed = true;
            while (changed) {
                changed = false;

                for (int r = 0; r < h; r++) {
                    for (int c = 0; c < w; c++) {
                        if (grid[r][c] != '1' || used[r][c]) {
                            continue;
                        }

                        if (touchesComponent(r, c, component)) {
                            used[r][c] = true;
                            component.push_back({r, c});
                            changed = true;
                        }
                    }
                }
            }

            organisms.insert(canonicalForm(component));
        }
    }

    cout << organisms.size() << '\n';

    return 0;
}

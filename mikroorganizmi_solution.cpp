#include <bits/stdc++.h>
using namespace std;

using Cell = pair<int, int>;

vector<Cell> normalizedRotation(const vector<Cell>& cells, int rotation) {
    vector<Cell> rotatedCells;
    rotatedCells.reserve(cells.size());

    int minRow = INT_MAX;
    int minCol = INT_MAX;

    for (auto [row, col] : cells) {
        int newRow, newCol;

        if (rotation == 0) {
            newRow = row;
            newCol = col;
        } else if (rotation == 1) {
            newRow = col;
            newCol = -row;
        } else if (rotation == 2) {
            newRow = -row;
            newCol = -col;
        } else {
            newRow = -col;
            newCol = row;
        }

        rotatedCells.push_back({newRow, newCol});

        minRow = min(minRow, newRow);
        minCol = min(minCol, newCol);
    }

    for (auto& [row, col] : rotatedCells) {
        row -= minRow;
        col -= minCol;
    }

    sort(rotatedCells.begin(), rotatedCells.end());

    return rotatedCells;
}

vector<Cell> canonicalShape(const vector<Cell>& cells) {
    vector<Cell> bestShape = normalizedRotation(cells, 0);

    for (int rotation = 1; rotation < 4; rotation++) {
        vector<Cell> currentShape = normalizedRotation(cells, rotation);

        if (currentShape < bestShape) {
            bestShape = move(currentShape);
        }
    }

    return bestShape;
}

vector<Cell> findConnectedComponent(
    vector<string>& grid,
    int startRow,
    int startCol
) {
    int height = grid.size();
    int width = grid[0].size();

    vector<Cell> component;
    vector<int> stack;

    stack.push_back(startRow * width + startCol);
    grid[startRow][startCol] = '0';

    int rowDirection[4] = {-1, 0, 1, 0};
    int colDirection[4] = {0, 1, 0, -1};

    while (!stack.empty()) {
        int currentPosition = stack.back();
        stack.pop_back();

        int row = currentPosition / width;
        int col = currentPosition % width;

        component.push_back({row, col});

        for (int direction = 0; direction < 4; direction++) {
            int nextRow = row + rowDirection[direction];
            int nextCol = col + colDirection[direction];

            bool insideGrid =
                nextRow >= 0 &&
                nextRow < height &&
                nextCol >= 0 &&
                nextCol < width;

            if (insideGrid && grid[nextRow][nextCol] == '1') {
                grid[nextRow][nextCol] = '0';
                stack.push_back(nextRow * width + nextCol);
            }
        }
    }

    return component;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int height, width;
    cin >> height >> width;

    vector<string> grid(height);

    for (int row = 0; row < height; row++) {
        cin >> grid[row];
    }

    set<vector<Cell>> distinctMicroorganisms;

    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            if (grid[row][col] == '1') {
                vector<Cell> component = findConnectedComponent(
                    grid,
                    row,
                    col
                );

                vector<Cell> shape = canonicalShape(component);
                distinctMicroorganisms.insert(shape);
            }
        }
    }

    cout << distinctMicroorganisms.size() << '\n';

    return 0;
}

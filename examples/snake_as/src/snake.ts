import * as w4 from "./wasm4"

// Full screen settings for FC PICO WASM-4
// Classic snake game style: larger cells, smaller grid
const GRID_WIDTH: i32 = 16;   // 256 / 16 = 16 cells
const GRID_HEIGHT: i32 = 15;  // 240 / 16 = 15 cells
const CELL_SIZE: i32 = 16;    // 16px per cell

export class Point {
    constructor(
        public x: i32,
        public y: i32
    ) {}

    equals(other: Point): bool {
        return this.x == other.x && this.y == other.y
    }
}

export class Snake {
    body: Array<Point> = [
        new Point(4, 2),
        new Point(3, 2),
        new Point(2, 2)
    ]
    direction: Point = new Point(1, 0)

    draw(): void {
        // Draw body (fill=3 green, stroke=4 bright green)
        w4.setFillStroke(3, 4)
        this.body.forEach(part => {
            w4.rect(
                part.x * CELL_SIZE,
                part.y * CELL_SIZE,
                CELL_SIZE,
                CELL_SIZE
            )
        })

        // Draw head (fill=4 bright green)
        w4.setFillColor(4)
        w4.rect(
            this.body[0].x * CELL_SIZE,
            this.body[0].y * CELL_SIZE,
            CELL_SIZE,
            CELL_SIZE
        )
    }

    update(): void {
        const body = this.body
        const head = unchecked(body[0])

        // Move body segments
        for (let i = body.length - 1; i > 0; i--) {
            unchecked(body[i].x = body[i - 1].x)
            unchecked(body[i].y = body[i - 1].y)
        }

        // Move head with wrap-around
        head.x = (head.x + this.direction.x) % GRID_WIDTH
        head.y = (head.y + this.direction.y) % GRID_HEIGHT

        if (head.x < 0) {
            head.x = GRID_WIDTH - 1
        }
        if (head.y < 0) {
            head.y = GRID_HEIGHT - 1
        }
    }

    up(): void {
        if (this.direction.y == 0) {
            this.direction.x = 0
            this.direction.y = -1
        }
    }

    down(): void {
        if (this.direction.y == 0) {
            this.direction.x = 0
            this.direction.y = 1
        }
    }

    left(): void {
        if (this.direction.x == 0) {
            this.direction.x = -1
            this.direction.y = 0
        }
    }

    right(): void {
        if (this.direction.x == 0) {
            this.direction.x = 1
            this.direction.y = 0
        }
    }

    isDead(): bool {
        const body = this.body
        const head = unchecked(body[0])

        for (let i = 1, len = body.length; i < len; i++) {
            if (unchecked(body[i]).equals(head)) {
                return true
            }
        }
        return false
    }
}

// Export constants for main.ts
export { GRID_WIDTH, GRID_HEIGHT, CELL_SIZE }

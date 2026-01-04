// ============================================================================
// Snake Game for FC PICO (256x240 full screen) - Go version
// ============================================================================

package main

import "cart/w4"

// ============================================================================
// Grid Settings for FC PICO WASM-4
// ============================================================================

const GRID_WIDTH = 16  // 256 / 16 = 16 cells
const GRID_HEIGHT = 15 // 240 / 16 = 15 cells
const CELL_SIZE = 16   // 16px per cell

// ============================================================================
// Point
// ============================================================================

type Point struct {
	X int
	Y int
}

// ============================================================================
// Snake
// ============================================================================

type Snake struct {
	Body      []Point
	Direction Point
}

func (s *Snake) Reset() {
	s.Body = []Point{
		{X: 4, Y: 2},
		{X: 3, Y: 2},
		{X: 2, Y: 2},
	}
	s.Direction = Point{X: 1, Y: 0}
}

func (s *Snake) Draw() {
	// Draw body (fill=3 green, stroke=4 bright green)
	w4.SetFillStroke(3, 4)

	for _, part := range s.Body {
		w4.Rect(part.X*CELL_SIZE, part.Y*CELL_SIZE, CELL_SIZE, CELL_SIZE)
	}

	// Draw head (fill=4 bright green)
	w4.SetFillColor(4)
	w4.Rect(s.Body[0].X*CELL_SIZE, s.Body[0].Y*CELL_SIZE, CELL_SIZE, CELL_SIZE)
}

func (s *Snake) Update() {
	// Move body segments
	for i := len(s.Body) - 1; i > 0; i-- {
		s.Body[i] = s.Body[i-1]
	}

	// Move head with wrap-around
	s.Body[0].X = (s.Body[0].X + s.Direction.X) % GRID_WIDTH
	s.Body[0].Y = (s.Body[0].Y + s.Direction.Y) % GRID_HEIGHT
	if s.Body[0].X < 0 {
		s.Body[0].X = GRID_WIDTH - 1
	}
	if s.Body[0].Y < 0 {
		s.Body[0].Y = GRID_HEIGHT - 1
	}
}

func (s *Snake) Up() {
	if s.Direction.Y == 0 {
		s.Direction.X, s.Direction.Y = 0, -1
	}
}

func (s *Snake) Down() {
	if s.Direction.Y == 0 {
		s.Direction.X, s.Direction.Y = 0, 1
	}
}

func (s *Snake) Left() {
	if s.Direction.X == 0 {
		s.Direction.X, s.Direction.Y = -1, 0
	}
}

func (s *Snake) Right() {
	if s.Direction.X == 0 {
		s.Direction.X, s.Direction.Y = 1, 0
	}
}

func (s *Snake) IsDead() bool {
	for index := 1; index < len(s.Body)-1; index++ {
		if s.Body[0] == s.Body[index] {
			return true
		}
	}
	return false
}

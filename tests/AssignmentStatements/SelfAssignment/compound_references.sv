module compound_references;
  struct packed { int x; int y; } items[3];
  int matrix[3][3];
  initial begin
    items[1].x = items[1].x; // expect-error at columns 5
    items[1].x = items[2].x;
    items[1].x = items[1].y;
    matrix[1][2] = matrix[1][2]; // expect-error at columns 5
    matrix[1][2] = matrix[2][1];
  end
endmodule

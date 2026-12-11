module for_indices(input int port_index);
  int a[4], matrix[4][4];
  int outer;
  logic [15:0] q;
  struct packed {int x;} items[4];
  initial begin
    for (int i = 0; i < 4; i++)
      a[i] = a[i]; // expect-error at columns 7
    for (int i = 0, j = 0; i < 4; i++) begin
      a[i] <= a[i]; // expect-error at columns 7
      a[j] = a[j]; // expect-error at columns 7
      matrix[i][j] = matrix[i][j]; // expect-error at columns 7
      matrix[i][j] = matrix[j][i];
      q[i +: 4] = q[i +: 4]; // expect-error at columns 7
      items[i].x = items[i].x; // expect-error at columns 7
    end
    for (outer = 0; outer < 4; outer++) begin
      a[outer] = a[outer]; // expect-error at columns 7
      a[port_index] = a[port_index]; // expect-error at columns 7
    end
    for (int i = 0, integer j = 0; i < 4; i++)
      matrix[i][j] = matrix[i][j]; // expect-error at columns 7
  end
endmodule

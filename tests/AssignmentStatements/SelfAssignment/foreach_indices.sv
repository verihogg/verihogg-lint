module foreach_indices;
  int a[4], matrix[2][3], i;
  logic [31:0] q;
  struct packed {int x; int y;} items[4];
  initial begin
    foreach (a[i]) begin
      a[i] = a[i]; // expect-error at columns 7
      q[i +: 4] = q[i +: 4]; // expect-error at columns 7
      items[i].x = items[i].x; // expect-error at columns 7
      foreach (matrix[i,j]) begin
        matrix[i][j] = matrix[i][j]; // expect-error at columns 9
      end
      a[i] = a[i]; // expect-error at columns 7
      begin : shadowed
        int i;
        a[i] = a[i]; // expect-error at columns 9
        a[i] = a[foreach_indices.i];
      end
    end
    foreach (matrix[,j]) matrix[0][j] = matrix[0][j]; // expect-error at columns 26
    a[i] = a[i]; // expect-error at columns 5
  end
  function void iterate();
    foreach (a[i]) a[i] = a[i]; // expect-error at columns 20
  endfunction
endmodule

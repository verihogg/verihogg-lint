module foreach_indices;
  int a[4], matrix[2][3], i;
  initial begin
    foreach (a[i]) begin
      a[i] = a[i]; // expect-error at columns 7
      a[i] = a[foreach_indices.i];
      foreach (matrix[i,j]) begin
        matrix[i][j] = matrix[i][j]; // expect-error at columns 9
        matrix[i][j] = matrix[j][i];
      end
    end
  end
endmodule

module for_indices;
  int a[4], matrix[4][4];
  initial begin
    for (int i = 0; i < 4; i++)
      a[i] = a[i]; // expect-error at columns 7
    for (int i = 0, j = 0; i < 4; i++) begin
      a[j] = a[j]; // expect-error at columns 7: a second declaration in the loop header
      matrix[i][j] = matrix[i][j]; // expect-error at columns 7
      matrix[i][j] = matrix[j][i];
    end
  end
endmodule

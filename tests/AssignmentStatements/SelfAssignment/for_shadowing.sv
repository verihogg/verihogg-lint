module for_shadowing(input int i);
  int a[4];
  initial begin : outer
    int i;
    for (int i = 0; i < 4; i++) begin
      a[i] = a[i]; // expect-error at columns 7
      a[i] = a[for_shadowing.i];
      for (int i = 0; i < 2; i++)
        a[i] <= a[i]; // expect-error at columns 9
    end
    a[i] = a[i]; // expect-error at columns 5
  end
endmodule

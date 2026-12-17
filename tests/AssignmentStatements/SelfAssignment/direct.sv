module direct;
  int a, b;
  initial begin
    a = a; // expect-error at columns 5
    a <= a; // expect-error at columns 5
    a = (a); // expect-error at columns 5
    a = b;
    a = a + 1;
    a += a;
  end
endmodule

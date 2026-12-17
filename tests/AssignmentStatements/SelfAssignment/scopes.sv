module scopes;
  int value;
  initial begin : local_scope
    int value;
    value = scopes.value;
    scopes.value = value;
    value = value; // expect-error at columns 5
  end
endmodule

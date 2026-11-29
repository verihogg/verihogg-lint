module scopes;
  int value;
  initial begin : local_scope
    int value;
    value = scopes.value;
    scopes.value = value;
    value = value;
  end
endmodule

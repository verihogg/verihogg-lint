module selectors;
  int values[4];
  int i, j;
  struct packed {int x; int y;} obj;
  initial begin
    values[i] = values[i];
    values[1] <= values[1];
    obj.x = obj.x;
    values[i] = values[j];
    obj.x = obj.y;
    values[i] = values[i] + 1;
    values[1] = values[2];
  end
endmodule

-- Write a SQL query to retrieve the ID and NAME of the three highest-scoring students, 
-- sorted by score in descending order. 
-- For students with matching scores, sort by ID in ascending order.

SELECT ID, NAME
FROM STUDENT
ORDER BY SCORE DESC, ID ASC
LIMIT 3;

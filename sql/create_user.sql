
-- Create a dedicated MySQL user.
-- Replace YOUR_PASSWORD with your own password.
CREATE USER 'cpp_app'@'127.0.0.1'
IDENTIFIED BY 'YOUR_PASSWORD';

-- Grant only the permissions required by the application.
GRANT SELECT, INSERT, UPDATE
ON cpp_http_server.*
TO 'cpp_app'@'127.0.0.1';

-- =====================================================
--  Practice Queries - Hospital DB
--  Har topic jo class me parha, uski example yahan hai.
--  (database.sql chalane ke baad yeh queries ek ek kar ke run karein)
-- =====================================================
USE hospital_db;

-- -----------------------------------------------------
-- SHOW CREATE TABLE  (table ka poora structure dekhna)
-- -----------------------------------------------------
SHOW CREATE TABLE appointment;

-- -----------------------------------------------------
-- ALTER TABLE ... ADD COLUMN
-- -----------------------------------------------------
ALTER TABLE patient ADD COLUMN blood_group VARCHAR(5);
UPDATE patient SET blood_group = 'B+' WHERE patient_id = 1;

-- -----------------------------------------------------
-- DROP CONSTRAINT  (CHECK constraint hatana aur wapis lagana)
-- -----------------------------------------------------
ALTER TABLE patient DROP CONSTRAINT chk_patient_age;
ALTER TABLE patient ADD CONSTRAINT chk_patient_age CHECK (age >= 0 AND age <= 120);

-- -----------------------------------------------------
-- DROP FOREIGN KEY / ADD FOREIGN KEY
-- doctor -> department wali FK ko RESTRICT se SET NULL banana
-- -----------------------------------------------------
ALTER TABLE doctor DROP FOREIGN KEY fk_doctor_dept;
ALTER TABLE doctor
    ADD CONSTRAINT fk_doctor_dept
    FOREIGN KEY (dept_id) REFERENCES department(dept_id)
    ON DELETE SET NULL;

-- -----------------------------------------------------
-- DROP PRIMARY KEY / ADD PRIMARY KEY
-- Note: department.dept_id doctor ki FK me REFERENCES hai,
-- is liye pehle FK hatani paregi, warna error aayega.
-- -----------------------------------------------------
ALTER TABLE doctor DROP FOREIGN KEY fk_doctor_dept;
ALTER TABLE department DROP PRIMARY KEY;
SHOW CREATE TABLE department;            -- ab PK nahi hai
ALTER TABLE department ADD PRIMARY KEY (dept_id);
ALTER TABLE doctor
    ADD CONSTRAINT fk_doctor_dept
    FOREIGN KEY (dept_id) REFERENCES department(dept_id)
    ON DELETE SET NULL;

-- -----------------------------------------------------
-- UPDATE
-- -----------------------------------------------------
UPDATE appointment SET status = 'Completed' WHERE appointment_id = 1;
UPDATE doctor SET phone = '0300-9999999' WHERE name = 'Dr. Ahmed Khan';

-- -----------------------------------------------------
-- DELETE
-- (appointment ki FK ON DELETE CASCADE hai, is liye patient delete
--  hone par us ki appointments bhi khud delete ho jayengi)
-- -----------------------------------------------------
DELETE FROM appointment WHERE status = 'Cancelled';
-- DELETE FROM patient WHERE patient_id = 5;

-- -----------------------------------------------------
-- JOINS
-- -----------------------------------------------------

-- INNER JOIN: har appointment ke saath patient aur doctor ka naam
SELECT a.appointment_id, p.name AS patient, d.name AS doctor, a.appt_date, a.status
FROM appointment a
INNER JOIN patient p ON a.patient_id = p.patient_id
INNER JOIN doctor  d ON a.doctor_id  = d.doctor_id;

-- LEFT JOIN: saare departments, chahe un me koi doctor na ho
SELECT dep.dept_name, d.name AS doctor
FROM department dep
LEFT JOIN doctor d ON dep.dept_id = d.dept_id;

-- RIGHT JOIN: saare doctors, chahe un ki koi appointment na ho
SELECT d.name AS doctor, a.appointment_id
FROM appointment a
RIGHT JOIN doctor d ON a.doctor_id = d.doctor_id;

-- 3-table JOIN + WHERE
SELECT p.name AS patient, d.name AS doctor, dep.dept_name
FROM appointment a
JOIN patient    p   ON a.patient_id = p.patient_id
JOIN doctor     d   ON a.doctor_id  = d.doctor_id
JOIN department dep ON d.dept_id    = dep.dept_id
WHERE dep.dept_name = 'Cardiology';

-- JOIN + GROUP BY: har doctor ki kitni appointments hain
SELECT d.name, COUNT(a.appointment_id) AS total_appointments
FROM doctor d
LEFT JOIN appointment a ON d.doctor_id = a.doctor_id
GROUP BY d.doctor_id, d.name;

-- -----------------------------------------------------
-- RELATIONAL ALGEBRA  <->  SQL
-- -----------------------------------------------------

-- Selection  σ age>40 (patient)
SELECT * FROM patient WHERE age > 40;

-- Projection  π name, phone (patient)
SELECT DISTINCT name, phone FROM patient;

-- σ + π :  π name ( σ gender='Female' (patient) )
SELECT name FROM patient WHERE gender = 'Female';

-- Cartesian Product  patient × doctor
SELECT * FROM patient, doctor;

-- Natural / Theta Join  doctor ⋈ doctor.dept_id = department.dept_id  department
SELECT * FROM doctor d, department dep WHERE d.dept_id = dep.dept_id;

-- Union  π patient_id(σ status='Pending'(appointment)) ∪ π patient_id(σ status='Completed'(appointment))
SELECT patient_id FROM appointment WHERE status = 'Pending'
UNION
SELECT patient_id FROM appointment WHERE status = 'Completed';

-- Set Difference  π patient_id(patient) − π patient_id(appointment)
-- (woh patients jin ki koi appointment nahi)
SELECT patient_id FROM patient
WHERE patient_id NOT IN (SELECT patient_id FROM appointment);

-- Rename  ρ P(patient)
SELECT P.name FROM patient AS P;

-- -----------------------------------------------------
-- RELATIONAL CALCULUS  <->  SQL
-- -----------------------------------------------------

-- Tuple Relational Calculus:
--   { t.name | patient(t) AND t.age > 40 }
SELECT t.name FROM patient t WHERE t.age > 40;

-- TRC with EXISTS:
--   { p.name | patient(p) AND ∃a ( appointment(a) AND a.patient_id = p.patient_id
--                                    AND a.status = 'Pending' ) }
SELECT p.name FROM patient p
WHERE EXISTS (SELECT * FROM appointment a
              WHERE a.patient_id = p.patient_id AND a.status = 'Pending');

-- Domain Relational Calculus:
--   { <n, s> | ∃id, ph, dept ( doctor(id, n, s, ph, dept) AND dept = 1 ) }
SELECT name, specialization FROM doctor WHERE dept_id = 1;
